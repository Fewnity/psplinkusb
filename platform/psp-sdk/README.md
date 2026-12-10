# Native Windows PSP-SDK build

From the PSPLINK repository root:

```powershell
.\scripts\Build-PspSdk.ps1 -Sdk ..\PSP-SDK -Configuration Debug
.\scripts\Build-PspSdk.ps1 -Sdk ..\PSP-SDK -Configuration Release
```

The SDK must already contain its Windows Clang/LLD toolchain and
`build/builtins/libpspbuiltins.a`. The build needs PowerShell; it does not
invoke WSL, PSPDEV, GCC, GNU make, `psp-config` or prebuilt PSPDEV libraries.

The script compiles the five core modules, discovers and builds every PSP tool
Makefile under `tools`, and adds the standalone `usbshell` module. This produces
13 PRX files plus `reboothook.bin`. It generates firmware/inter-module
imports and `.exp` exports, links with the SDK's runtime helpers, converts PRX
images and packages `PSP/GAME/PSPLINK/EBOOT.PBP`. Results are under
`build/psp-sdk/<configuration>`. The package includes a file manifest with
sizes and SHA-256 hashes, notices, plugin instructions and the sample shell
scripts. The PC programs remain a separate host build.
`PSPLINK-<configuration>.zip` contains the complete `PSP/GAME/PSPLINK` tree.

Optional PRX files include `remotejoy`, `debugmenu`, `scrkprintf`, `siokprintf`,
`usbkprintf`, `echo`, `webget` and `usbshell`. They are packaged but not autoloaded:
the loggers replace the same firmware handler, and `usbshell` is a legacy
newline-based alternative to the integrated shell. `reboothook.bin` retains its
original firmware 1.5 restriction. See the packaged `README.txt` for usage.

The native `webget` uses real firmware networking and HTTP/HTTPS/passive FTP
instead of libcurl, with profile connection, partial-write handling and cleanup
of failed downloads. It does not link the SDK's emulated networking runtime.
HTTPS compatibility is determined by the PSP firmware. FTPS, proxy settings
and percent-escaped FTP paths are outside this native implementation.

Run the host protocol tests from a Visual Studio Developer Command Prompt:

```bat
"..\PSP-SDK\clang+llvm-23.1.6-psp-x86_64-pc-windows-msvc\bin\clang.exe" -std=c11 -Wall -Wextra -Werror tools\tests\webget_protocol_test.c -o build\webget-protocol-test.exe
build\webget-protocol-test.exe
```

These twelve scenarios simulate firmware calls to test HTTP failures, truncated
responses, certificate-loading failures, FTP replies and commands, fragmented
transfers, short writes and network ownership cleanup. They do not test the
radio, TLS implementation or PSP hardware. RemoteJoy's native assembly was
also compared with the reference assembler: all 184 instruction bytes match.

PSPLINK opts into `PSPLINK_PSP_SDK` and includes the SDK's native `kernel.h`,
`thread.h`, `iofilemgr.h`, `displaysvc.h`, `usb.h` and libc interfaces. Fields
with different spellings are accessed through `platform/fields.h`. Kernel
interfaces still missing from the SDK are declared locally in `psplink_sdk.h`;
there is no `include/pspdev` directory or compatibility-header installation
in the SDK. Existing PSPDEV makefiles and source branches remain available.

The local kernel declarations and three helper sources (`threadutils.c`,
`interrupt.S`, `fpu.S`) derive from open-source PSPSDK revision
`3646c980a221f55042d50ea970e01299173a4483`, under BSD 3-Clause. See
`PSPSDK-LICENSE` and `PSPSDK-NOTICES.txt`. `imports.json` records firmware
library names, flags and NIDs from that revision and PSPLINK's own stub files.
It includes kernel/driver variants; user modules select user variants.

Native o32/EABI adapters move outgoing argument words 5..8 into t0..t3.
Export entries, firmware callbacks and the three HostFS ioctl/devctl/seek
callbacks allocate o32 stack argument space before calling C. Assembly calls
into C also reserve the o32 home area. Formatting stays in the SDK ABI so a
compiler-specific `va_list` is not passed into firmware `prnt`.

The port uses exact instruction words for Allegrex operations not accepted
by Clang's assembler. Comments retain their mnemonic. Encodings for cfc0,
ctc0, mfdr, mtdr, dbreak, dret, mfic and mtic were checked against the PSP
GNU assembler. WSL was used for this reference check, not for the build.

Debug and Release builds, selected ABI assertions and unresolved-symbol checks
are required before delivery. This is a new port: successful linking does not
validate startup, USB callbacks, debug exceptions or unload on hardware.
Keep the previous working PSPLINK installation until the new package has been
tested on a PSP. The build does not install or upload it automatically.

Packaging also validates PBP offsets, four-byte PARAM.SFO value alignment,
metadata bounds and the embedded MIPS PRX. This prevents the malformed SFO
produced by the initial packer from reaching the ZIP archive.

Local exit: hold START + SELECT for two seconds to return to the XMB. The
English hint is printed by the bootstrap and debug menu. A dedicated kernel
thread peeks at the pad without consuming input, so it remains available while
USB is disconnected. Other game buttons and the HOLD switch cancel the timer.
The debug menu's exit action uses the direct XMB path instead of ExitGame.

Host gesture tests (Visual Studio Developer Command Prompt):

    clang -std=c11 -Wall -Wextra -Werror tests\exit_buttons_test.c -o build\exit-buttons-test.exe
    build\exit-buttons-test.exe
