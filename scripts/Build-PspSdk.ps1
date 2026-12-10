#Requires -Version 5.1
[CmdletBinding()]
param(
    [Parameter(Mandatory = $true)][string]$Sdk,
    [ValidateSet('Debug','Release')][string]$Configuration = 'Debug',
    [string]$Output
)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$Sdk = (Resolve-Path -LiteralPath $Sdk).Path
if (!$Output) { $Output = Join-Path $root "build\psp-sdk\$Configuration" }
New-Item -ItemType Directory -Force -Path $Output | Out-Null
$Output = (Resolve-Path -LiteralPath $Output).Path
$port = Join-Path $root 'platform\psp-sdk'
$bin = Join-Path $Sdk 'clang+llvm-23.1.6-psp-x86_64-pc-windows-msvc\bin'
$clang = Join-Path $bin 'clang.exe'
$resource = (& $clang -print-resource-dir).Trim()
if ($LASTEXITCODE) { throw 'SDK Clang not available.' }
$catalog = Get-Content -LiteralPath (Join-Path $port 'imports.json') -Raw | ConvertFrom-Json
$arguments = Get-Content -LiteralPath (Join-Path $port 'arguments.json') -Raw | ConvertFrom-Json
$flags = @('--target=mipsel-unknown-none-elf','-mcpu=mips32',
    '-Xclang','-target-feature','-Xclang','+no-special2',
    '-Xclang','-target-feature','-Xclang','-mips4_32',
    '-mabi=32','-mfp32','-msingle-float','-mno-check-zero-division',
    '-mno-abicalls','-fno-pic','-G0','-ffreestanding','-fno-builtin',
    '-ffunction-sections','-fdata-sections','-nostdinc','-isystem',"$resource/include",
    '-I',"$Sdk/include",'-I',$port,'-I',"$root/usbhostfs",'-I',"$root/psplink",'-I',"$root/libpsplink",
    '-DPSPLINK_PSP_SDK=1','-D_PSP_FW_VERSION=271','-DPSP_FW_VERSION=271')
if ($Configuration -eq 'Debug') { $flags += @('-O0','-g') } else { $flags += '-O2' }
function Compile([string]$Source, [string]$Object) {
    & $clang @flags -c $Source -o $Object
    if ($LASTEXITCODE) { throw "Compilation failed: $Source" }
}
function Nid([string]$Name) {
    $sha = [Security.Cryptography.SHA1]::Create()
    try { [BitConverter]::ToUInt32($sha.ComputeHash([Text.Encoding]::ASCII.GetBytes($Name)),0) }
    finally { $sha.Dispose() }
}
function Exports([string]$Module, [string]$Destination) {
    $file = Join-Path $root "$Module/exports.exp"
    if (Test-Path -LiteralPath $file) { $lines = Get-Content -LiteralPath $file }
    else {
        $lines = @('PSP_EXPORT_START(syslib, 0, 0x8000)','PSP_EXPORT_FUNC(module_start)')
        if($Module -ne 'bootstrap'){$lines += 'PSP_EXPORT_FUNC(module_stop)'}
        $lines += @('PSP_EXPORT_VAR(module_info)','PSP_EXPORT_END')
    }
    $asm = [Collections.Generic.List[string]]::new()
    $adapted = @{}
    $index = 0
    foreach ($line in $lines) {
        if ($line -match '^PSP_EXPORT_START\((\w+),\s*(\w+),\s*(\w+)\)') {
            $library=$Matches[1]; $version=[Convert]::ToUInt32($Matches[2], $(if($Matches[2].StartsWith('0x')){16}else{10}))
            $attribute=[Convert]::ToUInt32($Matches[3], $(if($Matches[3].StartsWith('0x')){16}else{10}))
            $symbols=@()
        } elseif ($line -match '^PSP_EXPORT_(FUNC|VAR)\((\w+)\)') {
            $symbols += [pscustomobject]@{ Kind=$Matches[1]; Name=$Matches[2]; Nid=(Nid $Matches[2]) }
        } elseif ($line -match '^PSP_EXPORT_END\s*$') {
            $functions=@($symbols | Where-Object Kind -eq FUNC | Sort-Object Nid)
            $variables=@($symbols | Where-Object Kind -eq VAR | Sort-Object Nid)
            $ordered=@($functions)+@($variables)
            $asm.Add('.section .rodata.sceResident,"a",@progbits')
            $asm.Add("native_export_name_${index}:"); $asm.Add(".asciz `"$library`""); $asm.Add('.align 2')
            $asm.Add("native_export_table_${index}:")
            foreach ($symbol in $ordered) { $asm.Add(('.word 0x{0:X8}' -f $symbol.Nid)) }
            foreach ($symbol in $ordered) {
                $name=$symbol.Name
                if($name -eq 'module_info'){$name='__psp_module_info'}
                elseif($symbol.Kind -eq 'FUNC'){$adapted[$name]=$true;$name="native_export_entry_$name"}
                $asm.Add(".word $name")
            }
            $asm.Add('.section .lib.ent,"a",@progbits')
            if($library -eq 'syslib'){$asm.Add('.word 0')}else{$asm.Add(".word native_export_name_$index")}
            $asm.Add(('.word 0x{0:X8}' -f (($attribute -shl 16) -bor $version)))
            $asm.Add(('.word 0x{0:X8}' -f (($functions.Count -shl 16) -bor ($variables.Count -shl 8) -bor 4)))
            $asm.Add(".word native_export_table_$index")
            ++$index
        }
    }
    $asm.Add('.set noreorder')
    foreach($name in $adapted.Keys | Sort-Object) {
        $asm.Add(".section .text.native_export_entry_$name,`"ax`",@progbits")
        $asm.Add(".globl native_export_entry_$name");$asm.Add("native_export_entry_${name}:")
        $asm.Add('addiu $sp, $sp, -48');$asm.Add('sw $ra, 44($sp)')
        $asm.Add('sw $t0, 16($sp)');$asm.Add('sw $t1, 20($sp)')
        $asm.Add('sw $t2, 24($sp)');$asm.Add('sw $t3, 28($sp)')
        $asm.Add("jal $name");$asm.Add('nop');$asm.Add('lw $ra, 44($sp)')
        $asm.Add('jr $ra');$asm.Add('addiu $sp, $sp, 48')
    }
    $asm | Set-Content -LiteralPath $Destination -Encoding ASCII
}
function Imports([string[]]$Names, [bool]$Kernel, [string]$Destination) {
    $libraries=@{}
    foreach($name in $Names) {
        $property=$catalog.PSObject.Properties[$name]
        if(!$property) { throw "No import for unresolved symbol: $name" }
        $choices=@($property.Value | Where-Object { if($Kernel){$_.Library -match 'ForKernel$|_driver$'}else{$_.Library -notmatch 'ForKernel$|_driver$'} })
        if(!$choices.Count){$choices=@($property.Value)}
        $choice=$choices | Sort-Object @{Expression={if($_.Library -eq 'SysclibForKernel'){1}else{0}}},Library | Select-Object -First 1
        if(!$libraries.ContainsKey($choice.Library)){$libraries[$choice.Library]=@()}
        $libraries[$choice.Library]+=[pscustomobject]@{Name=$name;Nid=$choice.Nid;Flags=$choice.Flags}
    }
    $asm=[Collections.Generic.List[string]]::new(); $asm.Add('.set noreorder')
    foreach($library in $libraries.Keys | Sort-Object) {
        $symbols=@($libraries[$library] | Sort-Object Name)
        $asm.Add('.section .rodata.sceResident,"a",@progbits');$asm.Add("native_import_name_${library}:")
        $asm.Add(".asciz `"$library`"");$asm.Add('.align 2')
        $asm.Add('.section .lib.stub,"a",@progbits');$asm.Add(".word native_import_name_$library")
        $asm.Add(".word $($symbols[0].Flags)");$asm.Add(('.word 0x{0:X8}' -f (($symbols.Count -shl 16) -bor 5)))
        $asm.Add(".word native_import_nids_$library");$asm.Add(".word native_import_stubs_$library")
        $asm.Add('.section .rodata.sceNid,"a",@progbits');$asm.Add("native_import_nids_${library}:")
        foreach($symbol in $symbols){$asm.Add(".word $($symbol.Nid)")}
        $asm.Add('.section .sceStub.text,"ax",@progbits');$asm.Add("native_import_stubs_${library}:")
        foreach($symbol in $symbols){
            $name=$symbol.Name;$entry=$name;if($arguments.PSObject.Properties[$name]){$entry="native_sys_$name"}
            $asm.Add(".globl $entry");$asm.Add("${entry}:");$asm.Add('jr $ra');$asm.Add('nop')
        }
        foreach($symbol in $symbols){
            $name=$symbol.Name;$property=$arguments.PSObject.Properties[$name];if(!$property){continue}
            $count=[int]$property.Value
            if($count -gt 8){throw "Import ABI needs more than eight arguments: $name"}
            $asm.Add(".section .text.$name,`"ax`",@progbits");$asm.Add(".globl $name");$asm.Add("${name}:")
            for($i=4;$i -lt $count-1;++$i){$asm.Add(('lw $t{0}, {1}($sp)' -f ($i-4),($i*4)))}
            $asm.Add("j native_sys_$name");$asm.Add(('lw $t{0}, {1}($sp)' -f ($count-5),(($count-1)*4)))
        }
    }
    $asm | Set-Content -LiteralPath $Destination -Encoding ASCII
}
$package=Join-Path $Output 'PSP\GAME\PSPLINK'
New-Item -ItemType Directory -Force -Path $package | Out-Null
Compile (Join-Path $root 'tests/psp-sdk-abi.c') (Join-Path $Output 'kernel-abi.o')
$modules=@('usbhostfs','psplink_user','psplink','usbgdb','bootstrap')
foreach($tool in Get-ChildItem -LiteralPath (Join-Path $root 'tools') -Directory | Sort-Object Name) {
    if($tool.Name -ne 'reboothook' -and (Test-Path -LiteralPath (Join-Path $tool.FullName 'Makefile'))) {
        $modules += 'tools/' + $tool.Name
    }
}
$modules += 'usbshell'
$built=@()
foreach($module in $modules) {
    $directory=Join-Path $Output $module;New-Item -ItemType Directory -Force -Path $directory | Out-Null
    $makefile=Get-Content -LiteralPath (Join-Path $root "$module/Makefile") -Raw
    $target=[regex]::Match($makefile,'(?m)^TARGET\s*=\s*(\w+)').Groups[1].Value
    $userTool=$module -in 'tools/echo','tools/webget'
    $kernel=$makefile -match '(?m)^USE_KERNEL_LIBS\s*=\s*1'
    $leaf=Split-Path $module -Leaf
    $names=[regex]::Match($makefile,'(?m)^OBJS\s*=\s*(.+)$').Groups[1].Value -split '\s+'
    $objects=@()
    foreach($name in $names){
        $stem=$name -replace '\.o$','';if(!$stem -or $stem -eq 'exports'){continue}
        $source=@('.c','.S','.s' | ForEach-Object {Join-Path $root "$module/$stem$_"} | Where-Object {Test-Path -LiteralPath $_} | Select-Object -First 1)
        if(!$source.Count){throw "Missing source: $module/$stem"}
        $object=Join-Path $directory "$stem.o";Compile $source[0] $object;$objects+=$object
    }
    $sources=@("$Sdk/runtime/modinfo.S")
    if($module -ne 'psplink_user'){$sources+=@("$Sdk/runtime/libc/string.c","$Sdk/runtime/libc/stdio.c","$Sdk/runtime/libc/stdlib.c","$port/runtime.c")}
    if($module -in 'usbhostfs','psplink','usbgdb'){$sources+="$port/interrupt.S"}
    if($module -eq 'usbhostfs'){$sources+="$port/callbacks.S"}
    if($module -eq 'psplink'){$sources+=@("$port/fpu.S","$port/threadutils.c")}
    if($module -in 'bootstrap','tools/debugmenu','tools/scrkprintf','tools/echo'){$sources+=@("$port/bootstrap_screen.c","$Sdk/runtime/gu_font.c")}
    if($userTool){$sources+="$port/user_main.c"}
    if($module -in 'tools/remotejoy','tools/usbkprintf'){$sources+="$port/interrupt.S"}
    $index=0;foreach($source in $sources){$object=Join-Path $directory "runtime-$index.o";Compile $source $object;$objects+=$object;++$index}
    $exportSource=Join-Path $directory 'exports.S';Exports $module $exportSource
    $exportObject=Join-Path $directory 'exports.o';Compile $exportSource $exportObject;$objects+=$exportObject
    $partial=Join-Path $directory 'partial.o'
    & "$bin/ld.lld.exe" -r -m elf32ltsmip -o $partial @objects
    if($LASTEXITCODE){throw "Partial link failed: $module"}
    $unresolved=@(& "$bin/llvm-nm.exe" --undefined-only $partial | ForEach-Object {if($_ -match '\bU\s+(\S+)$'){$Matches[1]}} | Where-Object {$_ -ne '_gp' -and $_ -notmatch '^__(?:add|sub|mul|div|mod|fix|float|extend|trunc|eq|ne|lt|le|gt|ge|unord|ash|lsh|clz|ctz|cmp|u?div|u?mod|u?cmp)'})
    $importSource=Join-Path $directory 'imports.S';Imports $unresolved $kernel $importSource
    $importObject=Join-Path $directory 'imports.o';Compile $importSource $importObject;$objects+=$importObject
    $elf=Join-Path $directory "$leaf.elf"
    & "$bin/ld.lld.exe" -m elf32ltsmip -T "$Sdk/runtime/layout.ld" --entry=native_export_entry_module_start --defsym=__psp_module_base=0 --emit-relocs --gc-sections '-z' 'dead-reloc-in-nonalloc=.debug_*=0xffffffff' -o $elf @objects "$Sdk/build/builtins/libpspbuiltins.a"
    if($LASTEXITCODE){throw "Link failed: $module"}
    $remaining=@(& "$bin/llvm-nm.exe" --undefined-only $elf)
    if($LASTEXITCODE -or $remaining.Count){throw "Unresolved symbols in $module : $remaining"}
    $name=$target
    & "$Sdk/scripts/psp-make-prx.ps1" -Elf $elf -Out (Join-Path $package "$name.prx")
    if(!$?){throw "PRX conversion failed: $module"}
    $built += [pscustomobject]@{ Source=$module; File="$name.prx"; Kernel=$kernel }
    Write-Output "Built $module"
}
$reboot=Join-Path $Output 'tools\reboothook'
New-Item -ItemType Directory -Force -Path $reboot | Out-Null
Compile "$root/tools/reboothook/reboothook.S" "$reboot/reboothook.o"
& "$bin/ld.lld.exe" -m elf32ltsmip -Ttext=0x883E0000 --entry=_start -o "$reboot/reboothook.elf" "$reboot/reboothook.o"
if($LASTEXITCODE){throw 'Reboot hook link failed.'}
& "$bin/llvm-objcopy.exe" --only-section=.text -O binary "$reboot/reboothook.elf" "$package/reboothook.bin"
if($LASTEXITCODE){throw 'Reboot hook extraction failed.'}
Copy-Item -LiteralPath "$root/tools/reboothook/README" -Destination "$package/REBOOTHOOK-README.txt" -Force
Write-Output 'Built tools/reboothook'
Copy-Item -LiteralPath "$root/psplink/psplink.ini" -Destination $package -Force
& "$Sdk/scripts/psp-make-pbp.ps1" -Elf (Join-Path $package 'psplink_boot.prx') -Out (Join-Path $package 'EBOOT.PBP') -Title 'PSPLink v3.2.1' -Icon "$root/bootstrap/psplink.png" -LargeMemory
if (!$?) { throw 'EBOOT packaging failed.' }
$pbpReport = & "$Sdk/scripts/Test-PspPbp.ps1" -Path (Join-Path $package 'EBOOT.PBP') -RequirePrx
Copy-Item -LiteralPath "$root/LICENSE" -Destination $package -Force
Copy-Item -LiteralPath "$port/PSPSDK-LICENSE" -Destination $package -Force
Copy-Item -LiteralPath "$port/PSPSDK-NOTICES.txt" -Destination $package -Force
Copy-Item -LiteralPath "$Sdk/LICENSE" -Destination (Join-Path $package 'PSP-SDK-LICENSE') -Force
Copy-Item -LiteralPath "$port/PACKAGE-README.txt" -Destination (Join-Path $package 'README.txt') -Force
$scripts=Join-Path $package 'scripts'
New-Item -ItemType Directory -Force -Path $scripts | Out-Null
Get-ChildItem -LiteralPath (Join-Path $root 'scripts') -File -Filter '*.sh' | Copy-Item -Destination $scripts -Force
$inventory=@()
foreach($name in @($built | ForEach-Object File)+@('EBOOT.PBP','reboothook.bin','psplink.ini')) {
    $file=Join-Path $package $name
    if(!(Test-Path -LiteralPath $file) -or (Get-Item -LiteralPath $file).Length -eq 0){throw "Missing package file: $name"}
    $inventory += [pscustomobject]@{ File=$name; Bytes=(Get-Item -LiteralPath $file).Length; SHA256=(Get-FileHash -LiteralPath $file -Algorithm SHA256).Hash }
}
[pscustomobject]@{ Configuration=$Configuration; Modules=$built; Files=$inventory; PbpFormatValidated=$true; SfoValueOffset=$pbpReport.SfoValueOffset; HardwareValidated=$false } |
    ConvertTo-Json -Depth 5 | Set-Content -LiteralPath (Join-Path $package 'build-manifest.json') -Encoding UTF8
Write-Output "Validated package: $($built.Count) PRX, EBOOT.PBP, reboot hook, configuration and notices"
$archive=Join-Path $Output "PSPLINK-$Configuration.zip"
# Build a fresh archive first. Explorer/preview tools may hold the old ZIP open.
$pendingArchive=Join-Path $Output ("PSPLINK-$Configuration-"+[guid]::NewGuid().ToString('N')+'.zip')
Compress-Archive -LiteralPath (Join-Path $Output 'PSP') -DestinationPath $pendingArchive
try {
    Move-Item -LiteralPath $pendingArchive -Destination $archive -Force -ErrorAction Stop
} catch {
    $archive=Join-Path $Output ("PSPLINK-$Configuration-"+(Get-Date -Format 'yyyyMMdd-HHmmssfff')+'.zip')
    Move-Item -LiteralPath $pendingArchive -Destination $archive -ErrorAction Stop
    Write-Warning "Could not replace the previous ZIP; use the new archive: $archive"
}
Write-Output "Archive: $archive"
Write-Output "Package: $package"
