# Archaic on VMS

The parts that all systems share (Colors, Pictures, Updates, Porting ...) are in [AGENTS.md](../AGENTS.md).

## Running on VMS

- **VAX/VMS 5.5-2** with DECwindows (XUI, X11) and DEC's TCP/IP, UCX 3.3, on a VAXstation II/GPX in SIMH.
  The user's VM (`~/VM/VAX`, SIMH from `~/code/simh`, branch `mcp`), not a kit yet.
  Archaic is installed there: `SYS$SYSDEVICE:[ARCHAIC]`, the `ARCHAIC` command (`SYS$MANAGER:APPS_LOGIN.COM`),
  and Archaic in the Session Manager's Applications menu.
- **OpenVMS 8.4 (HP) on Itanium**, with DECwindows Motif (CDE) and HP TCP/IP Services 5.7, on an HP rx2660
  in LEMU (`qemu-system-ia64`). The user's VM (`~/VM/IA64_VMS84`), not a kit.
  Archaic is installed there: `SYS$SYSDEVICE:[ARCHAIC]`, and the `ARCHAIC` command for all users
  (`SYS$MANAGER:APPS_LOGIN.COM`, which `SYLOGIN.COM` calls).
  Release binary: `archaic-vmsia64`. Copy it to VMS as `ARCHAIC.EXE` (FTP: in binary mode).
- It needs the DEC C run-time library `DECC$SHR` (and `CMA$TIS_SHR`): VMS 5.5-2 gets them from the kit
  AACRT060 (DEC C/C++ Run-Time Components V6.0).
- Release binary: `archaic-vmsvax`. Copy it to VMS as `ARCHAIC.EXE` (FTP: in binary mode).
  A copy through NFS is Stream_LF: it runs too. Or build it on VMS: see Building on VMS.
- Make a symbol for it (in `LOGIN.COM`), then start it in a DECterm:

  ```
  $ ARCHAIC :== $DUA0:[ARCHAIC]ARCHAIC.EXE
  $ ARCHAIC
  ```

  `SPAWN/NOWAIT/INPUT=NL: ARCHAIC` keeps the DECterm free.
- **Ctrl-Q** quits. Next Screen and Prev Screen (LK201) scroll.
  In SIMH's window, the PC's Page Down is Next Screen and End is Prev Screen (Page Up is Remove).
- Archaic looks for WRP at `http://192.168.1.10:8080/`: your computer, on the LAN.
  Elsewhere: `ARCHAIC HOST:8080`, or define `WRP` (a logical name or a symbol: DEC C's `getenv()` reads both).
- DCL makes words lower case. Put an address with capitals in quotes: `ARCHAIC "http://host/Page"`.
  Also the window size: `ARCHAIC "=880x700+120+130"`.

## Building on VMS

It needs DEC C (5.6 tested on the VAX, HP C 7.3 on Itanium), the DECwindows headers (`DECW$INCLUDE`)
and UCX or TCP/IP Services (DEC C's library has the sockets). `mkvms.com` is the same for both.

1. Copy `src/mkvms.com` and these files of `src` to a folder on VMS: `archaic.h`, `page.h`, `candle.h`, `main.c`, `page.c`,
   `html.c`, `http.c`, `gif.c`, `pic.c`, `update.c`, `nsock.c`, `x11.c`.
   Use FTP, or an NFS share.
2. Build:

   ```
   $ SET DEFAULT DUA0:[ARCHAIC]
   $ @MKVMS
   ```

   `ARCHAIC.EXE` is 280 blocks (143 KB) on the VAX, 898 blocks (460 KB) on Itanium.
3. Test: `ARCHAIC -t "http://HOST/test/data/hn2.gif"` prints the item and its sum, with no window.

## VMS: what to know

| Thing | VAX VM | Itanium VM |
|---|---|---|
| Computer | VAXstation II/GPX (MicroVAX II) in SIMH (`microvax2`, `set cpu model=VAXstationGPX`), 16 MB | HP rx2660 (one Itanium 2) in LEMU (`-M hp-rx2660`), 4 GB |
| System | VAX/VMS 5.5-2, DEC C 5.6 | OpenVMS 8.4 (HP), HP C 7.3 |
| Screen | QDSS, 1024 x 864 in 16 colors (4 planes, PseudoColor) | ATI ES1000, 1280 x 1024, 24-bit TrueColor (Archaic: 216 colors) |
| Window system | DECwindows XUI (X11), the Session Manager. Not Motif | DECwindows Motif, CDE |
| Network | XQ (Q-bus Ethernet), UCX 3.3 (BSD sockets in DEC C's library) | Broadcom BCM5704, HP TCP/IP Services 5.7 (the same sockets) |

- `SYSID` is `vmsvax` on the VAX (DEC C defines `VMS` and `vax`), `vmsia64` on Itanium (`VMS` and `__ia64`).
- On Itanium the sources build with no other change. The notes below are from the VAX port.
- Copy the sources in by FTP in binary mode. On OpenVMS 8.4 the FTP server's text mode lost 9 bytes of `main.c`.
- DEC C's headers have no folders: `<types.h>`, `<socket.h>`, `<in.h>`, `<netdb.h>`, `<inet.h>`,
  `<unixio.h>`, `<timeb.h>`, `<stat.h>`, `<fcntl.h>`. `<sys/types.h>` is not found.
- `<X11/Xlib.h>`: `mkvms.com` defines the logical name `X11` as `DECW$INCLUDE`.
  A file named `X11` then goes to that logical name: `mkvms.com` names `X11.C` and `X11.OBJ` with their types.
- XUI's `Xlib.h` declares no functions: `x11.c` compiles with `/WARNINGS=DISABLE=IMPLICITFUNC`.
- The display's `ConnectionNumber` is an event flag, not a file, and `select()` takes only sockets.
  So `g_fd()` is -1, and a wait for the display looks at `XPending()` 5 times, 1/50 s apart (`lib$wait`).
- No `ioctl()` (no `FIONBIO`): the connect waits, and the window is not drawn meanwhile.
- No `gettimeofday()` (`ftime()`), no `unlink()` or `link()` (`remove()`).
- `sprintf()` prints nothing and returns -1 for a precision of 1023 or more (`%.1500s`).
  `main.c` copies the long URLs with `scopy()`. This is a C rule for all ports now (AGENTS.md).
- VMS 5.5 has no `SET FILE/ATTRIBUTE`. An image runs in any record format.
- `argv[0]` is the full file name, lower case, with its version: `node$dua0:[archaic]archaic.exe;2`.
- Updates (`update.c`):
  - The new Archaic is a new version of `ARCHAIC.EXE` (`;3` after `;2`). The old version stays:
    `PURGE` deletes it. There is no `archaic.old`.
  - The file gets fixed 512-byte records, as `LINK` makes them: `creat()` with `"rfm=fix", "mrs=512"`.
  - `access()` does not work on a folder: Archaic makes and deletes `archaic.tmp` to see if it can write there.
    If not: "To upgrade, start archaic as SYSTEM".
- The image uses `DECW$XLIBSHR`, `DECC$SHR`, `CMA$TIS_SHR`, `VAXCRTL`, `LIBRTL` and `MTHRTL`.
  A link with DEC C's static library (`DECCRTL.OLB`) fails: XUI's Xlib uses the older VAX C library,
  and their data (`STDIN`, `_CTYPE_` ...) does not agree (`%LINK-E-SHRPSCLNG`).

## Tests

- 2026-12-06, VAX/VMS 5.5-2 in SIMH (a copy of the user's VM, on SIMH's NAT), WRP 4.14.5 on your computer
  (`127.0.0.1:8088`; `ARCHAIC 10.0.2.2:8088`):
  - `-t`, the 8 GIFs in `test/data`, with no `-c` and with `-c 256`: the same sums as on macOS.
  - The window, 16 colors: picture test "AB8 is used". Wikipedia's OpenVMS article, Next Screen, Prev Screen,
    the scroll bar's arrow, a click on a link (the VAX-11 article), Ctrl-Q.
  - `WRP` as a symbol and as a logical name. `SPAWN/NOWAIT/INPUT=NL: ARCHAIC`.
  - `-u`, with a web server's file `archaic-update` as WRP's answer (version 99.0, a build of the same
    sources with that `IDENT`): `ARCHAIC.EXE;3` is 99.0, `;2` stays, and the next `-u` says 99.0 is the newest.
    A wrong CRC: "came broken", and no new file.
- 2026-12-06, the user's VM: built from the same sources, `-t` with 2 GIFs: the same sums. The release file, copied in
  through NFS (Stream_LF), runs.
- 2026-12-06, OpenVMS 8.4 on Itanium (the user's VM in LEMU, on the LAN), WRP 4.14.3 on your computer (the default
  address, `192.168.1.10:8080`). Built with `@MKVMS`:
  - `-t`, the 8 GIFs in `test/data`, with no `-c` and with `-c 256`: the same sums as on macOS.
  - The window, in CDE: picture test "AB8 is used". Wikipedia's OpenVMS article, a search, scroll, links, Ctrl-Q.
  - `-u`, as on the VAX (a 99.0 build as WRP's answer): `ARCHAIC.EXE;2` is 99.0, `;1` stays.
    A wrong CRC: "came broken", and no new file. WRP's own answer: no `archaic-vmsia64` in the release.
