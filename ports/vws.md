# Archaic on VWS

VWS (VAX Workstation Software) is DEC's window system on the VAXstation before DECwindows.
Programs draw with UIS, DEC's own graphics library: no X11. `uis.c` is the display for it.

The parts that all systems share (Colors, Pictures, Updates, Porting ...) are in [AGENTS.md](../AGENTS.md).
Archaic with DECwindows (X11) on VMS: [vms.md](vms.md).

## Running on VWS

| VM (SIMH, VAXstation II/GPX) | System | Window system | Network | Build |
|---|---|---|---|---|
| `~/VM/VWS32` | MicroVMS 4.7 | VWS 3.2 | CMU-OpenVMS/IP 6.3 | VAX C 2.4: `@MKVWS CMU` |
| `~/VM/VWS43` | VAX/VMS 5.4 | VWS 4.3 | UCX 1.3 | VAX C 3.2: `@MKVWS` |
| `~/VM/VWS45` | VAX/VMS 5.5-2 | VWS 4.5 | UCX 2.0D | VAX C 3.2: `@MKVWS` |

- Each VM has a portable kit (`vaxstation2gpx-vms47-vws32-simh.tar.lz`, `-vms54-vws43-`, `-vms552-vws45-`),
  with Archaic in `SYS$SYSDEVICE:[ARCHAIC]` and the `ARCHAIC` command (`SYS$MANAGER:APPS_LOGIN.COM`).
- All three are on SIMH's NAT with the fixed address 10.0.2.15. The default WRP is `http://10.0.2.2:8080/` (your computer).
  Elsewhere: `ARCHAIC 10.0.2.2:PORT`.
- Type `ARCHAIC` in a VT220 window (Workstation Options, "Create new VT220 window").
  Click the `KB` box in Archaic's title bar to give it the keyboard.
- Next Screen and Prev Screen scroll, the arrows up and down a quarter of the window, Find goes to the top,
  F11 (Esc) stops a load. Ctrl-Q quits.
- The color menu: 16d for 16 colors (the GPX has 4 planes: Archaic gets 12 colors, see below).

## Building on VMS

1. Copy `src/mkvws.com` and these files of `src` to a folder on VMS: `archaic.h`, `page.h`, `candle.h`, `main.c`, `page.c`, `html.c`,
   `http.c`, `gif.c`, `pic.c`, `update.c`, `uis.c`, and `nsock.c` (UCX) or `ncmu.c` (CMU-IP).
   In SIMH: an ANSI tape (`attach -r -f tq0 ANSI-VMS file,file,...`), then `MOUNT/OVERRIDE=IDENTIFICATION MUA0:`
   and `COPY MUA0:*.* []`. Put a few files on each tape: with many files SIMH's tape loses its place (`TAPEPOSLOST`).
2. Build:

   ```
   $ SET DEFAULT SYS$SYSDEVICE:[ARCHAIC.SRC]
   $ @MKVWS          ! VMS 5: VAX C 3.2, UCX
   $ @MKVWS CMU      ! MicroVMS 4.7: VAX C 2.4, CMU-IP
   ```

   `ARCHAIC.EXE` is 235 blocks (120 KB) with VAX C 2.4, 295 blocks (151 KB) with VAX C 3.2.
3. Test: `ARCHAIC -t "http://10.0.2.2:8080/"` prints WRP's page (its items and forms), with no window.

## UIS: what to know

- UISDC routines: device coordinates, pixels, with 0,0 at the bottom left of the window.
  Archaic's row y is UIS row wh - y. An image's rows go (y1, y2], its columns [x1, x2).
- No display list (`UIS$DISABLE_DISPLAY_LIST`): VWS keeps the covered parts of a window itself, so there is no expose event.
- 8-bit images (`UISDC$IMAGE`) need the writing mode `UIS$C_MODE_COPY`: the default (overlay) draws only bit 0.
  4 bits a pixel is refused.
- Colors: a virtual color map (`UIS$CREATE_COLOR_MAP`) of 12 on a 4-plane GPX: 16 less the 4 that VWS keeps.
  0 white, 1 black, 2 to 11 a picture's colors. VWS loads the map of the active window: the other windows
  (and the banner) show wrong colors meanwhile.
- Input comes in ASTs: keys (`UIS$SET_KB_AST`), buttons and moves (`UISDC$SET_BUTTON_AST`, `UISDC$SET_POINTER_AST`),
  a new size (`UIS$SET_RESIZE_AST`: then the program must call `UIS$RESIZE_WINDOW`), the close (`UIS$SET_CLOSE_AST`:
  it stops VWS's own exit). The ASTs fill a queue and `SYS$WAKE` ends `g_event`'s `SYS$HIBER`.
- The keyboard goes to a window when its `KB` box is clicked (or with the Cycle key, F5).
- `UISDC$MEASURE_TEXT` takes (wd, atb, text, &w, &h). The font is `DTABER0003WK00PG0001UZZZZ02A000` (15 pixels).
- VWS 3.2 (MicroVMS 4.7) has all the UIS and UISDC routines `uis.c` uses, and the same headers
  (`SYS$LIBRARY:UISENTRY.H`, `UISUSRDEF.H`).
- VWS menus (and SIMH's mouse): a click right after a move is sometimes lost. Rest the pointer, then click.

## VAX C: what to know

- VAX C 2.4 (MicroVMS 4.7) has no prototypes: `mkvws.com CMU` compiles with `/DEFINE=(NOPROTO=1,VAXC=1)`.
  The sources compile with no warnings. VAX C 3.0 and 3.2 need VMS 5.0 and 5.2.
- A macro with its own name (`#define select select`) stops VAX C (`MAXMACNEST`): `nsock.c` and `update.c`
  call a function with another name.
- `file.h`, not `fcntl.h`. No `unistd.h`. `creat()` takes RMS options: `"rfm=fix", "mrs=512"`.
- main's 0 goes to VMS as it is: an empty warning (`%NONAME-W-NOMSG`). With `VAXC` main.c's main is `archaic`,
  and `uis.c` has the `main` that returns VMS's success.
- Link with `SYS$SHARE:VAXCRTL/SHARE` (an options file): there is no `VAXCRTL.OLB`.
- VAX C 3.2 on `main.c` needs a big page file: 60000 blocks (`SYPAGSWPFILES.COM`) and `PGFLQUOTA` 100000 for SYSTEM.

## Network: what to know

- UCX 1.3 and 2.0 (`nsock.c`, `UCXIPC`): the sockets are in `SYS$LIBRARY:UCX$IPC.OLB`.
  `select()` takes int masks (no `fd_set`), and `send()` and `recv()` move the bytes (VAX C's `read()` and `write()` take no socket).
- CMU-OpenVMS/IP 6.3 (`ncmu.c`, `CMUIP`), for VMS 4.4 to 4.7: `$QIO` to the device `INET$DEVICE` (`IP0:`).
  - `IO$_CREATE` opens: P1 the host (ASCIZ, 20 bytes at most; the ACP reads `10.0.2.2` as an address), P2 the port,
    P3 0, P4 1 (active), P5 0 (TCP), P6 the time-out. `IO$_READVBLK` reads, `IO$_WRITEVBLK` sends (P3 1: push),
    `IO$_DELETE` closes. The status block: status, bytes, then CMU's error when the status is `SS$_ABORT`.
  - `ncmu.c` keeps one read going on each connection, with an event flag, and waits 1/20 s with `$SETIMR` and `$WFLOR`.
  - IPACP 6.3 takes TCP segments of about 1024 bytes at most, and asks for that (`Variable:MAX_TCP_DATASIZE:1024`).
    SIMH's NAT (slirp) did not read the MSS of the guest's SYN and sent 1448 bytes: no data came in.
    Fixed in SIMH (`slirp/tcp_input.c`, the VWS32 kit's `bin/simh-kit.patch`).
  - The first IPACP after a boot gives XQA0 the address 00-00-00-00-00-00: no packet comes in.
    The VM's `CMUIP_STARTUP.COM` starts IPACP, stops it (`NETEXIT`) and starts it again.

## Tests

- 2026-12-24, 0.15 on MicroVMS 4.7 (VWS 3.2, CMU-IP) and VAX/VMS 5.4 (VWS 4.3, UCX): live updates, drag, typing, `-u`, Ctrl-Q.
  In 2 colors the same pixels as after a reload; in 16 colors up to 5 wrong pixels in the picture's last column (0.14 too).
  - VAX/VMS 5.5-2 (VWS 4.5) runs the file that VMS 5.4 linked: `-t`, live updates, links, typing, Ctrl-Q.
  - MicroVMS: a live update takes 6 s now and then, and a clock on the page can stop for about 14 s.
    Probably `n_close()` waits (`IO$_DELETE` with `$QIOW`).
  - MicroVMS: some updates end with `120831 of 120832 bytes came`, as with 0.14. Nothing is installed then: try again.
- 2026-12-09, MicroVMS 4.7 with VWS 3.2 and CMU-IP 6.3 (`~/VM/VWS32` in SIMH, NAT), WRP 4.14.5 on the host (`10.0.2.2:8089`):
  - `-t`: WRP's start page, 33 items, 1 form.
  - The window: picture test "AB8 is used", a search, the color menu 16d, Wikipedia's VAXstation article,
    a link, Next Screen, Ctrl-Q. After a reboot: `-t` again.
- 2026-12-08 and 2026-12-09, VAX/VMS 5.4 with VWS 4.3 and UCX 1.3, VAX/VMS 5.5-2 with VWS 4.5 and UCX 2.0D (SIMH, NAT):
  the window with WRP, pages and links in 16 colors, Ctrl-Q.
