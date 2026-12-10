PSPLINK - native Windows PSP-SDK build

Copy this entire directory to PSP/GAME/PSPLINK on the Memory Stick.
Launch EBOOT.PBP from the PSP's Game menu as usual.

Exit PSPLINK: hold START + SELECT for 2 seconds to return to the XMB.
Release and press again to make another attempt. The physical HOLD switch
must be off. This works independently of the USB/PC connection.

Core modules:
  psplink.prx, psplink_user.prx, usbhostfs.prx, usbgdb.prx,
  psplink_boot.prx (also embedded in EBOOT.PBP).

Optional tools, loaded manually from the PSPLINK shell:
  ldstart remotejoy.prx    Remote screen capture / controller input
  ldstart debugmenu.prx    Debug menu (L+R+Start+Select)
  ldstart usbkprintf.prx   Kernel logs over USB
  ldstart siokprintf.prx   Kernel logs over the serial port
  ldstart scrkprintf.prx   Kernel logs on the PSP display
  ldstart echo.prx        USB asynchronous channel echo example
  ldstart webget.prx URL output [Wi-Fi-profile-number]

webget uses firmware HTTP/HTTPS and passive FTP. It defaults to Wi-Fi profile 1,
or reuses the active connection. HTTPS is limited by the PSP firmware's TLS and
certificate support. FTP supports anonymous or URL user:password credentials,
IPv4/DNS, optional ports and binary downloads. Proxy settings, FTPS and percent-
escaped FTP paths are not implemented by this native downloader.

usbshell.prx is the optional legacy, newline-based standalone USB shell; the
normal PSPLINK shell is already integrated in psplink.prx. Do not autoload it
alongside the normal shell. The legacy shell does not use modern pspsh framing.

The three kprintf plugins replace the same firmware logging callback: select
one output at a time. Optional plugins are not enabled in psplink.ini by this
build. Loading everything at startup is not required for a complete package.

reboothook.bin is the original PSP firmware 1.5-specific helper. See
REBOOTHOOK-README.txt. It is included for completeness and is not activated.

build-manifest.json lists generated files with sizes and SHA-256 hashes.
Both Debug and Release are compiled/linked with Windows Clang/LLD. Hardware
behavior remains unvalidated; preserve the previous working PSP installation.
PC-side utilities and RemoteJoy viewers are separate programs, not PSP files.
