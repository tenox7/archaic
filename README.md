# Archaic Web Browser

Archaic provides ultra fast and smooth web browsing experience for vintage computers.

![Archaic on Mac OS 7.5.3: typing in Gmail, dragging Google Maps, a live clock and a game of chess](screenshots/macos7.gif)

Archaic is a dedicated client of **[WRP, the Web Rendering Proxy](https://github.com/tenox7/wrp)**.
WRP is a proxy server that runs on a modern computer. It renders each web page as a picture
with a click map (image map). WRP does all the hard parts: HTTPS, JavaScript, Page Layout, CSS, fonts. Archaic displays it locally on your vintage machine.

![Archaic on the old computer, WRP on a modern computer, the website on a server](screenshots/diagram.png)

## Why is Archaic better than Netscape/Mosaic/IE/etc?

Vintage browsers from before CSS and JS era have several critical shortcomings. They lack precise, absolute element positioning, margin/padding control. This only came in with CSS. Browser window size reporting and scroll-bar position and on demand loading (AJAX) appeared only with JavaScript.

Archaic having it's own client window can provide WRP with window dimensions, scroll-bar position, number of colors, grab and send keystrokes. 

It runs a quick performance test to determine the download and decoding speeds. It automatically
negotiates the most optimal image encoding format and compression based on the machine and link speed.

Most importantly however, Archaic can live stream sub-page updates, much like VNC.

In addition, Archaic is very small and simple and can be built for platforms that never had any browser.

## Screenshots

![Archaic in LEMU (QEMU): HP-UX 9.05 with HP VUE on an HP 9000/715, showing Wikipedia in 216 colors](screenshots/lemu-hpux.png)<br>
HP-UX 9.05 with HP VUE on an HP 9000/715 (LEMU)

![Archaic in LEMU (QEMU): Windows NT 3.1 on a Pentium PC, showing Wikipedia in 216 colors](screenshots/lemu-nt.png)<br>
Windows NT 3.1 on a Pentium PC (LEMU)

![Archaic in LEMU (QEMU): OS/2 Warp PowerPC Edition on an IBM 40P, showing Wikipedia in 216 colors](screenshots/os2ppc.png)<br>
OS/2 Warp PowerPC Edition on an IBM 40P (LEMU)

![Archaic in Hatari: Idris on an Atari Mega ST, showing Wikipedia](screenshots/hatari.png)<br>
Idris on an Atari Mega ST (Hatari)

![Archaic in FreeBee: the AT&T UNIX PC (3B1), showing Wikipedia](screenshots/freebee.png)<br>
AT&T UNIX PC 3B1 (FreeBee)

![Archaic on a DMD 5620 terminal (the Blit) in layers, on an AT&T 3B2 with UNIX System V Release 3.2, showing Wikipedia](screenshots/dmd5620.png)<br>
DMD 5620 terminal (the Blit) on an AT&T 3B2, UNIX System V Release 3.2

![Archaic in LEMU (QEMU): SunOS 4.1.4 with SunView on a SPARCstation 5, showing Wikipedia in color](screenshots/lemu.png)<br>
SunOS 4.1.4 with SunView on a SPARCstation 5 (LEMU)

![Archaic in TME: SunOS 3.5 with SunView on a Sun-3/160, showing Wikipedia](screenshots/tme.png)<br>
SunOS 3.5 with SunView on a Sun-3/160 (TME)

![Archaic in LEMU (QEMU): Solaris 2.5.1 for PowerPC with OpenWindows on an IBM 40P, showing Wikipedia's Solaris article in 216 colors](screenshots/lemu-solaris.png)<br>
Solaris 2.5.1 for PowerPC with OpenWindows on an IBM 40P (LEMU)

![Archaic in 86Box: DG/UX R4.20 on a Pentium PC, showing Wikipedia in 216 colors](screenshots/86box-dgux.png)<br>
DG/UX R4.20 on a Pentium PC (86Box)

![Archaic in LEMU (QEMU): AIX 3.2.5 on an IBM RS/6000 7006, showing Wikipedia in 216 colors](screenshots/lemu-aix.png)<br>
AIX 3.2.5 on an IBM RS/6000 7006 (LEMU)

![Archaic in LEMU (QEMU): AIX PS/2 1.3 on a 486 PC, showing Wikipedia in 216 colors](screenshots/lemu-aixps2.png)<br>
AIX PS/2 1.3 on a 486 PC (LEMU)

![Archaic in gxemul: Ultrix 4.5 with DECwindows on a DECstation 5000/200, showing Wikipedia in 216 colors](screenshots/gxemul.png)<br>
Ultrix 4.5 with DECwindows on a DECstation 5000/200 (gxemul)

![Archaic in LEMU (QEMU): MIPS RISC/os 4.52 with RISCwindows on a MIPS RS2030, showing Wikipedia's MIPS Technologies article in 216 colors](screenshots/lemu-riscos.png)<br>
MIPS RISC/os 4.52 with RISCwindows on a MIPS RS2030 (LEMU)

![Archaic in LEMU (QEMU): Sony NEWS-OS 6.1.2 on a Sony NWS-4000, showing Wikipedia's Sony NEWS article in 216 colors](screenshots/lemu-newsos.png)<br>
Sony NEWS-OS 6.1.2 on a Sony NWS-4000 (LEMU)

![Archaic in LEMU (QEMU): OMRON UniOS-U 1.40 with uwm on an OMRON LUNA-68K, 1280 x 1024, showing Wikipedia's LUNA article in 216 colors](screenshots/lemu-unios.png)<br>
OMRON UniOS-U 1.40 on an OMRON LUNA-68K (LEMU)

![Archaic in LEMU (QEMU): xv6 on a RISC-V virt machine, 1024 x 768, showing Wikipedia's xv6 article in 216 colors](screenshots/lemu-xv6.png)<br>
xv6, MIT's teaching Unix, on RISC-V (LEMU)

![Archaic in Snow: System 6.0.8 on a Macintosh IIcx, showing Wikipedia](screenshots/snow.png)<br>
System 6.0.8 on a Macintosh IIcx (Snow)

![Archaic in Snow: Mac OS 7.5.3 on a Macintosh IIcx, showing Wikipedia in 216 colors](screenshots/snow-macos7.png)<br>
Mac OS 7.5.3 on a Macintosh IIcx (Snow)

![Archaic in ARAnyM: FreeMiNT 1.19 with XaAES on an Atari Falcon-class 68040, showing Wikipedia in color](screenshots/aranym.png)<br>
FreeMiNT 1.19 with XaAES on an Atari Falcon-class 68040 (ARAnyM)

![Archaic in Hatari: TOS 2.06 with GEM on an Atari Mega ST, mono 640x400, STinG on a NetUSBee, showing Wikipedia](screenshots/tos-mono.png)<br>
TOS 2.06 with GEM on an Atari Mega ST, black and white (Hatari)

![Archaic in Hatari: EmuTOS 1.4 with GEM on an Atari Falcon030, 640x480 in 256 colors, STinG on a NetUSBee, showing Wikipedia in 216 colors](screenshots/tos-color.png)<br>
EmuTOS 1.4 with GEM on an Atari Falcon030, 256 colors (Hatari)

![Archaic in Hatari: NetBSD 6.1.4 with X11 on an Atari TT030, mono 1280x960, showing Reddit](screenshots/hatari-netbsd.png)<br>
NetBSD 6.1.4 with X11 on an Atari TT030 (Hatari)

![Archaic in Hatari: Atari System V 1.1-06 (UNIX System V Release 4.0) with X11 on an Atari TT030, mono 1280x960, showing the Atari-Forum](screenshots/hatari-asv.png)<br>
Atari System V 1.1-06 with X11 on an Atari TT030 (Hatari)

![Archaic in Hatari: MINIX 2.0.2 with MGR on an Atari Mega STE, mono 640x400, showing Wikipedia's Minix article](screenshots/hatari-minix.png)<br>
MINIX 2.0.2 with MGR on an Atari Mega STE (Hatari)

![Archaic in LEMU (QEMU): A/UX 3.1.1 with the Finder on a Quadra 800, showing Wikipedia in 216 colors](screenshots/lemu-aux.png)<br>
A/UX 3.1.1 on a Quadra 800 (LEMU)

![Archaic in LEMU (QEMU): A/UX 2.0 with the Finder on a Macintosh IIx, showing Wikipedia in black and white](screenshots/aux2.png)<br>
A/UX 2.0 on a Macintosh IIx (LEMU)

![Archaic in LEMU (QEMU): A/UX 1.1 on a Macintosh IIx, showing Wikipedia in 216 colors](screenshots/aux1.png)<br>
A/UX 1.1 on a Macintosh IIx (LEMU)

![Archaic in LEMU (QEMU): UnixWare 1.0 with the UnixWare Desktop on a Pentium PC, showing Wikipedia in 216 colors](screenshots/lemu-unixware1.png)<br>
UnixWare 1.0 on a Pentium PC (LEMU)

![Archaic on Sequent DYNIX/ptx 4.1.3 with Motif, showing Wikipedia's Sequent article in 216 colors](screenshots/lemu-ptx.png)<br>
DYNIX/ptx 4.1.3 on a Sequent EISA 486 (LEMU)

![Archaic in LEMU (QEMU): NCR MP-RAS 3.02 with Motif on a Pentium III PC, showing Wikipedia's NCR article in 216 colors](screenshots/lemu-mpras.png)<br>
NCR MP-RAS 3.02 with Motif on a Pentium III PC (LEMU)

![Archaic in LEMU (QEMU): SCO XENIX 386 2.3.4 with MGR on a 486 PC, showing Wikipedia's MGR article](screenshots/lemu-xenix.png)<br>
SCO XENIX 386 2.3.4 with MGR (LEMU)

![Archaic in LEMU (QEMU): SCO XENIX 386 2.3.4 on the console with SCO CGI on a 486 PC, VGA 640x480 in 16 colors, showing Wikipedia's SCO article](screenshots/lemu-xenix-cgi.png)<br>
SCO XENIX 386 2.3.4 on the console with SCO CGI (LEMU)

![Archaic in LEMU (QEMU): QNX 2.21 with QNX Windows on a 486 PC, showing Wikipedia's QNX article in 216 colors](screenshots/lemu-qnx2.png)<br>
QNX 2.21 with QNX Windows on a 486 PC (LEMU)

![Archaic in LEMU (QEMU): QNX 4.25 with Photon 1.14 on a Pentium III PC, 1280 x 1024, showing Wikipedia's QNX article](screenshots/lemu-qnx4.png)<br>
QNX 4.25 with Photon 1.14 on a Pentium III PC (LEMU)

![Archaic in LEMU (QEMU): QNX 6.5 with Photon on a Pentium III PC, 1280 x 1024, showing Wikipedia's QNX article](screenshots/lemu-qnx6.png)<br>
QNX 6.5 with Photon on a Pentium III PC (LEMU)

![Archaic in LEMU (QEMU): INTERACTIVE UNIX 2.2 with X11 on a 486 PC and a LaserView Plus screen, showing Wikipedia at 1664 x 1200](screenshots/lemu-isc.png)<br>
INTERACTIVE UNIX 2.2 with X11 on a LaserView Plus screen (LEMU)

![Archaic in LEMU (QEMU): 9front (Plan 9) with rio on a PC, 1024 x 768, showing Wikipedia's Plan 9 from Bell Labs article in 216 colors](screenshots/lemu-plan9.png)<br>
9front (Plan 9) with rio on a PC (LEMU)

![Archaic in SIMH: VAX/VMS 5.5-2 with DECwindows on a VAXstation II/GPX, showing Wikipedia's OpenVMS article in 16 colors](screenshots/simh-vms.png)<br>
VAX/VMS 5.5-2 with DECwindows on a VAXstation II/GPX (SIMH)

![Archaic in SIMH: MicroVMS 4.7 with VWS 3.2 on a VAXstation II/GPX, showing Wikipedia's VAXstation article in 16 colors](screenshots/simh-vws.png)<br>
MicroVMS 4.7 with VWS 3.2 on a VAXstation II/GPX (SIMH)

![Archaic in LEMU (QEMU): OpenVMS 8.4 with DECwindows Motif (CDE) on an HP rx2660 (Itanium), 1280 x 1024, showing Wikipedia's OpenVMS article in 216 colors](screenshots/lemu-vms-ia64.png)<br>
OpenVMS 8.4 with DECwindows Motif (CDE) on an HP rx2660, Itanium (LEMU)

## Platforms

| System | Window system | Network | Get it |
|---|---|---|---|
| Whitesmiths Idris 3.14 on the Atari ST | X10 | TCP/IP over SLIP | release: `archaic-idris`, or in the Idris kit |
| AT&T UNIX PC (3B1, PC 7300) | its own | WIN/TCP on its Ethernet board | release: `archaic-3b1`, or in the 3B1 kit |
| UNIX System V Release 3.2 on an AT&T 3B2 | layers, on a DMD 5620 terminal (the Blit) | WIN/3B on its Ethernet board | release: `archaic-3b2`, or in the 3B2 kit |
| SunOS 4.1 on a Sun-4 (SPARC) | SunView, in color | BSD sockets | release: `archaic-sun4`, or in the SunOS 4 kit |
| SunOS 3.5 on a Sun-3 (68020) | SunView | BSD sockets | release: `archaic-sun3`, or in the Sun-3 kit |
| Solaris 2.5.1 on PowerPC (IBM 40P) | X11, in color | BSD sockets | release: `archaic-solaris251ppc`, or in the Solaris PowerPC kit |
| HP-UX 9 on an HP 9000/700 (PA-RISC) | X11, in color | BSD sockets | release: `archaic-hpux9`, or in the HP-UX kit |
| HP-UX 9.10 on an HP 9000/370 (68030) | X11, in color | BSD sockets | release: `archaic-hpux9m68k`, or in the HP-UX 9.10 68k kit |
| HP-UX 7.0 on an HP 9000/370 (68030) | X11 or Windows/9000, in color | BSD sockets | release: `archaic-hpux7m68k` (X11), `archaic-hpux7m68kw9k` (Windows/9000) |
| DG/UX R4.20 on a PC (Intel) | X11, in color | BSD sockets | release: `archaic-dgux`, or in the DG/UX kit |
| AIX 3.2 on an IBM RS/6000 | X11, in color | BSD sockets | release: `archaic-aix3`, or in the AIX kit |
| AIX PS/2 1.3 on a PC (486) | X11, in color | BSD sockets | release: `archaic-aixps2`, or in the AIX PS/2 kit |
| AIX 5.1 on an HP i2000 (Itanium) | X11 (CDE), in color | BSD sockets | release: `archaic-aixia64`, or in the AIX 5.1 Itanium kit |
| Ultrix 4.5 on a DECstation (MIPS) | X11 (DECwindows), in color | BSD sockets | release: `archaic-ultrix4`, or in the DECstation kit |
| MIPS RISC/os 4.52 on a MIPS RS2030 (R2000) | X11 (RISCwindows), in color | BSD sockets | release: `archaic-mipsriscos`, or in the RISC/os kit |
| Sony NEWS-OS 3.2 to 6.1.2 on a Sony NEWS (68k and MIPS) | X11 (Motif, twm), in color | BSD sockets | release: `archaic-newsosm68k` (3 and 4), `archaic-newsos4mips`, `archaic-newsos501mips` (5.0.1), `archaic-newsos5mips` (5.0.2 and 6) |
| OMRON UniOS-U 1.40 on an OMRON LUNA-68K (68030) | X11 (uwm), in color | BSD sockets | release: `archaic-uniosm68k` |
| VAX/VMS 5.5-2 on a VAXstation II/GPX | X11 (DECwindows), in color | UCX TCP/IP | release: `archaic-vmsvax`, or build it on VMS: `@MKVMS` |
| MicroVMS 4.7, VAX/VMS 5.4 and 5.5-2 on a VAXstation II/GPX | VWS (UIS), in color | CMU-IP or UCX | release: `archaic-vmsvaxvwscmu` (CMU-IP), `archaic-vmsvaxvws` (UCX), or build it on VMS: `@MKVWS` |
| OpenVMS 8.4 on an HP rx2660 (Itanium) | X11 (DECwindows Motif, CDE), in color | HP TCP/IP Services | release: `archaic-vmsia64`, or build it on VMS: `@MKVMS` |
| Mac OS 6 (System 6) on a 68k Mac (Mac II) | QuickDraw, in color | MacTCP | release: `archaic-macos6.dsk` (a floppy image), or `make mac` |
| Mac OS 7.5 on a 68k Mac (Mac II) | QuickDraw, in color, multitasking | Open Transport | release: `archaic-macos7.dsk` (a floppy image), or `make mac` |
| FreeMiNT on an Atari (ARAnyM: TT/Falcon-class 68040) | GEM (XaAES), in color | MiNTNet (BSD sockets) | `make mint`: `archaic-mint.prg` |
| TOS on an Atari ST, STE, TT or Falcon | GEM, in color with 16 colors or more | STinG (NetUSBee, EtherNEC) | `make tos`: `archaic-tos.prg` |
| NetBSD 6 and newer on a 68k machine (Atari TT) | X11 | BSD sockets (NetUSBee, EtherNEC) | release: `archaic-netbsdm68k`, or `make` on NetBSD |
| A/UX 1.1 on a 68k Mac (Mac IIx) | the A/UX Toolbox (QuickDraw), in color | BSD sockets | in the A/UX 1.1 kit, or build it on A/UX: `sh mkaux` |
| A/UX 2.0 on a 68k Mac (Mac IIx) | the A/UX Toolbox (QuickDraw), multitasking | BSD sockets | in the A/UX 2.0 kit, or build it on A/UX: `sh mkaux` |
| A/UX 3.1 on a 68k Mac (Quadra) | the A/UX Toolbox (QuickDraw), in color, multitasking | BSD sockets | in the A/UX kit, or build it on A/UX: `sh mkaux` |
| Dell UNIX System V Release 4.0 (Issue 2.2) on a PC (Intel) | X11, in color | BSD sockets | release: `archaic-dellunix`, or in the Dell UNIX kit |
| UnixWare 1.0 (UNIX System V Release 4.2) on a PC (Intel) | X11, in color | BSD sockets | release: `archaic-unixware1` |
| Sequent DYNIX/ptx 4.1 on an EISA 486 | X11, in color, on an X server on the network | BSD sockets | release: `archaic-ptx4` |
| NCR MP-RAS 3.02 (System V Release 4) on a PC (Intel) | X11, in color | BSD sockets | release: `archaic-mpras` |
| SCO XENIX 386 2.3.4 on a PC (386, 486) | MGR, X11, SCO CGI (the console) | BSD sockets (SCO TCP/IP) | release: `archaic-xenix386` (MGR), `archaic-xenix386x11` (X11), `archaic-xenix386cgi` (SCO CGI), or build it on XENIX: `make`, `make xenix11`, `make xenixcgi` |
| INTERACTIVE UNIX 2.2 (System V Release 3.2) on a PC (386, 486) | X11, in color | BSD sockets (ISC TCP/IP) | release: `archaic-isc` |
| QNX 2.15 and 2.21 on a PC (486) | QNX Windows, in color | SpiderTCP | `archaic-qnx2` |
| QNX 4.25 on a PC (Pentium) | Photon 1.14, in color | TCP/IP 5 (BSD sockets) | `archaic-qnx4` |
| QNX 6.0 to 6.5 on a PC | Photon, in color | BSD sockets | `archaic-qnx60` (6.0), `archaic-qnx6` (6.1 to 6.5) |
| Atari System V 1.1-06 (UNIX System V Release 4.0) on an Atari TT030 | X11 | BSD sockets (Riebl card) | release: `archaic-asv`, or in the ASV disk `asv-ultimate` |
| MINIX 2.0.2 on an Atari ST or Mega STE | MGR | MINIX's TCP/IP (`/dev/tcp`), SLIP | in the MINIX kit, or build it on MINIX: `sh mkminixst` |
| xv6 (MIT's teaching Unix) on RISC-V and x86-64 | the whole screen, in color (the kernels of LEMU's kits) | microps (TCP/IP) | in the xv6 kits `xv6-riscv64-lemu` and `xv6-x86_64-lemu`, or `sh mkxv6` |
| 9front (Plan 9) on a PC (386) or arm64 | rio (libdraw), in color | APE's BSD sockets | release: `archaic-plan9386`, `archaic-plan9arm64`, or build it on 9front: `cd src; mk` |
| Windows NT 3.1 and newer on x86, MIPS and Alpha, NT 3.51 and newer on PowerPC, NT 3.5 and 4.0 on ARM (PINT, the Raspberry Pi) | Win32 (GDI), in color | Winsock | `make nt`: `archaic-ntx86.exe`, `archaic-ntmips.exe`, `archaic-ntalpha.exe`, `archaic-ntppc.exe`, `archaic-ntarm.exe` |
| OS/2 Warp PowerPC Edition on an IBM 40P | Presentation Manager, in color | its own TCP/IP: SLIP on COM2, to `slirpbridge` on the host | release: `archaic-os2ppc.exe`, or build on OS/2 Warp 4 (Intel) with IBM's PowerPC SDK: `mkos2ppc.cmd` (see [ports/os2ppc.md](ports/os2ppc.md)) |
| a terminal with sixel graphics (DECterm, a VT340, `xterm -ti vt340`): experimental | sixel images in the terminal, over telnet, ssh or a serial line | BSD sockets | `make sixel`, on Ultrix `sh mkultrix sixel` (see [ports/sixel.md](ports/sixel.md)) |
| Unix | X11 | BSD sockets | `make` |
| macOS | Cocoa | BSD sockets | `make cocoa` |
| anything with SDL 2 | SDL 2 | BSD sockets | `make sdl` |
| Unix, in a terminal with sixel graphics (a VT340, xterm -ti vt340), over telnet, ssh or a serial line | sixel, in color | BSD sockets | `make sixel` |
| no window (tests, automation) | screenshots to files | BSD sockets | `make headless` |

The binaries are in [releases](https://github.com/tenox7/archaic/releases).
The code is plain old C, written to port to DOS, OS/2, Win16 and others.

## Quick start

1. Run [WRP](https://github.com/tenox7/wrp) on another computer: `wrp`. It listens on port 8080.
2. On the old computer, start `archaic` and type WRP's address in its window: `HOST:8080`. It remembers it.
   Or give it at the start: `archaic HOST:8080`.

## Using it

WRP's form is one line at the top of the window:

| Part | Does |
|---|---|
| address box, Go | load a page. ![clear](screenshots/icons/x.png) clears the box |
| ![back](screenshots/icons/bk.png) | back |
| ![stop](screenshots/icons/st.png) | stop loading |
| ![reload](screenshots/icons/re.png) | reload |
| ![live updates](screenshots/icons/lv.png) | live updates, on (black) or off: the parts of the page that change come by themselves |
| ![Backspace](screenshots/icons/bs.png) ![Return](screenshots/icons/rt.png) ![keys](screenshots/icons/k.png) | only with an older WRP: Backspace, Return and text for the web page |
| ![zoom](screenshots/icons/z.png) | zoom |
| ![colors](screenshots/icons/c.png) | colors, with d (dither) or n (no dither): 256d, 216n ... (only on a display with colors) |
| ![dither](screenshots/icons/d.png) | dither, in black and white: 2p (only photos: sharp text, the default), 2d (all), 2n (none) |

To type into the web page, just type: the keys go to its box.
Return sends it. To choose a box, click it in the picture.
With live updates, the picture shows what you type. Without them, the status line shows it: `Keys: text_`.
A new picture comes after 3 s with no keys (not on the 3B1, Idris and the DMD 5620).
With an older WRP: type in ![keys](screenshots/icons/k.png), then click ![Return](screenshots/icons/rt.png).

| Key | Does |
|---|---|
| Return | Return for the web page (in the address box: load the page) |
| Tab | the web page's next box |
| Esc | stop loading |
| Page Up, Page Down, Space, b | scroll a window (Space and b: when no box has the keyboard) |
| ↑, ↓, mouse wheel | scroll a quarter of a window |
| right button (DMD 5620: the middle one) | scroll: top half of the window up, bottom half down |
| drag on the picture | goes to the web page: a map moves with it (with live updates) |
| Ctrl-Q | quit |

The 3B1's own keys (Exit, Page, Prev) and the window frames of the 3B1, SunView, the Mac and GEM work too.

Where the window system has no scroll bar, Archaic draws its own, in the style of the Atari ST's GEM:

![Archaic's own scroll bar at the right, in GEM style: Wikipedia's Atari ST article](screenshots/scrollbar.png)

```
archaic [-g WxH+X+Y] [-a] [-c n] [-f type] [-t] [-v] [-o file] [-s script] [-r n] [-l n] [-u] [-n] [--version] [--help] [url]
```

| Option | Does |
|---|---|
| `url` | WRP's address, like `10.0.2.2:8080` |
| `-g WxH+X+Y` | window size and place |
| `-a` | also show WRP's M, T and C menus |
| `-c n` | pictures in n colors (2 to 256) |
| `-f type` | ask WRP for one type of pictures: `gif`, `abm`, `abm3`, `ab8` or `small` |
| `-t` | test mode: no window |
| `-v` | status messages also to stderr |
| `-o file` | save the first picture (PBM or PPM) |
| `-s script` | play a script, then quit |
| `-r n` | a new picture n seconds after you stop typing into the page (default 3, 0 never) |
| `-l n` | live updates: 1 (default) or 0, none |
| `-u` | update Archaic now, then quit |
| `-n` | no updates |
| `--version` | show the version, then quit |
| `--help` | show all the options, then quit |

Archaic updates itself through WRP. Once a run it asks WRP for a newer Archaic.
Started as root, it installs it. Else it says that a newer one is out.

## Building

```
make              # ./archaic: X11 (on macOS: XQuartz)
make cocoa        # ./archaic-cocoa: a macOS window
make sdl          # ./archaic-sdl: SDL 2
make headless     # ./archaic-headless: no window
make sixel        # ./archaic-sixel: a terminal with sixel graphics
make mac          # src/build-mac/Archaic.dsk: Mac OS 6 and 7.5 on a 68k Mac (Retro68, in Docker)
make mint         # ./archaic-mint.prg: FreeMiNT with GEM on the Atari (m68k-atari-mint gcc, in Docker)
make tos          # ./archaic-tos.prg: TOS with GEM and STinG on the Atari (the same gcc, in Docker)
make test         # the tests (need ImageMagick)
```

On the old systems, copy the sources in, then:

| System | Build | Compiler |
|---|---|---|
| Idris | `sh mkinc`, then `sh mk` | Whitesmiths C 3.2 |
| 3B1 | `sh mkunixpc` | gcc 2.5.8 |
| 3B2 with a DMD 5620 | `sh mk3b2` | AT&T's cc (C Issue 4.2), and `dmdcc` for the terminal |
| SunOS 3 and 4 | `sh mksunview` | Sun's cc |
| Solaris 2 | `sh mksolaris` | gcc, or Sun's cc |
| HP-UX 7 | `sh mkhpux7` | HP's cc |
| HP-UX 9 | `sh mkhpux` | HP's cc |
| DG/UX R4.20 | `sh mkdgux` | DG/UX's cc (GCC 2.7.2) |
| AIX 3.2 | `sh mkaix` | IBM's XL C 1.3, or gcc 2.7.2 |
| AIX PS/2 1.3 | `sh mkaixps2` | MetaWare High C R2.2g |
| Ultrix 4 | `sh mkultrix` | Ultrix's cc, or gcc 3.0.4 |
| A/UX 1.1, 2 and 3 | `sh mkaux` | A/UX's cc, with the A/UX Toolbox (libmac) |
| Dell UNIX | `sh mkdellunix` | Dell's cc (`-Xa`) |
| UnixWare 1.0 | `sh mkunixware1` | USL's cc (`-Xa`) |
| DYNIX/ptx 4 | `sh mkptx` | Sequent's cc (`-Xa`) |
| NCR MP-RAS 3 | `sh mkmpras` | NCR's cc (`-Xa`) |
| INTERACTIVE UNIX | `sh mkisc` | ISC's cc |
| MINIX 2.0.2 (Atari ST) | `sh mkminixst` | gcc |
| xv6 (RISC-V, x86-64) | `sh mkxv6 XV6DIR`, on your computer | a riscv64 or an x86_64 gcc |
| QNX 2 | `sh mkqnx2` | C86 Plus (`cq`), and nasm for `qnx0.asm` |
| QNX 4 | `sh mkqnx4` | Watcom C 10.6 (`cc`) |
| QNX 6 | `sh mkqnx6` | gcc |

With the whole repository, `make` runs the right script on AIX, HP-UX, DG/UX, Ultrix, SunOS, Solaris 2, A/UX, Dell UNIX, UnixWare 1 and INTERACTIVE UNIX.
`CC=gcc make` uses gcc where the script takes it.

Which files to copy and how, the facts of each system, and how to port:
see [AGENTS.md](AGENTS.md).

## Roadmap

MGR, the Blit with mux on Research Unix,
SunView on the Sun-2, SunWindows on SunOS 1, VWS and EWS on the VAX,
NeWS and Display PostScript, Windows 1 and 2, OS/2 1.x,
Tektronix 4010, 4014 and 4105 terminals. Plan 9 RIO.

## License

Apache License 2.0, like WRP. See `LICENSE`.
