# Archaic on VMS

The parts that all systems share (Colors, Pictures, Updates, Porting ...) are in [AGENTS.md](../AGENTS.md).

## Running on VMS

- **VAX/VMS 5.5-2** with DECwindows (XUI, X11) and DEC's TCP/IP, UCX 3.3, on a VAXstation II/GPX in SIMH.
  The user's VM (`~/VM/VAX`, SIMH from `~/code/simh`, branch `mcp`), not a kit yet.
  Archaic is installed there: `SYS$SYSDEVICE:[ARCHAIC]`, the `ARCHAIC` command (`SYS$MANAGER:APPS_LOGIN.COM`),
  and Archaic in the Session Manager's Applications menu.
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

It needs DEC C (5.6 tested), the DECwindows headers (`DECW$INCLUDE`) and UCX (DEC C's library has the sockets).

1. Copy `src/mkvms.com` and these files of `src` to a folder on VMS: `archaic.h`, `candle.h`, `main.c`,
   `html.c`, `http.c`, `gif.c`, `pic.c`, `update.c`, `nsock.c`, `x11.c`.
   Use FTP, or an NFS share.
2. Build:

   ```
   $ SET DEFAULT DUA0:[ARCHAIC]
   $ @MKVMS
   ```

   `ARCHAIC.EXE` is 247 blocks (126 KB).
3. Test: `ARCHAIC -t "http://HOST/test/data/hn2.gif"` prints the item and its sum, with no window.

## VMS: what to know

| Thing | VAX VM |
|---|---|
| Computer | VAXstation II/GPX (MicroVAX II) in SIMH (`microvax2`, `set cpu model=VAXstationGPX`), 16 MB |
| Screen | QDSS, 1024 x 864 in 16 colors (4 planes, PseudoColor) |
| Window system | DECwindows XUI (X11), the Session Manager. Not Motif |
| Network | XQ (Q-bus Ethernet), UCX 3.3 (BSD sockets in DEC C's library) |

- `SYSID` is `vmsvax` (DEC C defines `VMS` and `vax`).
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
