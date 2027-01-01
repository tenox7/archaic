# Archaic on HP-UX 7

The parts that all systems share (Colors, Pictures, Updates, Porting ...) are in [AGENTS.md](../AGENTS.md).

HP-UX 7.0 on the 68k (HP 9000 Series 300) has two window systems, and Archaic has a build for each:

| Build | Window system | Display file | System name |
|---|---|---|---|
| `archaic` | X11R3 (HP's, with hpwm) | `x11.c` | `hpux7m68k` |
| `archaic9000` | HP Windows/9000, drawn with Starbase | `w9k.c`, `fb.c` | `hpux7m68kw9k` |

## Running on HP-UX 7

- **HP-UX 7.0** on an HP 9000/370 (68030) in QEMU (LEMU's `hp9k370`). Kit: `hpux70tape-hp9k370-lemu`,
  on osarchive in `os/hpux/Qemu/`. It has X11, Windows/9000, Starbase and HP's C compiler.
- Release binaries: `archaic-hpux7m68k` (X11) and `archaic-hpux7m68kw9k` (Windows/9000).
  Copy one to HP-UX as `/usr/local/bin/archaic` (or `archaic9000`), then `chmod 755` it.
- **X11:** log in as `root` on the console, type `xinit`, then `archaic` in the hpterm.
  From a telnet login: `DISPLAY=unix:0 archaic &`.
- **Windows/9000:** log in as `root` on the console (not in X), type `wmstart`, then `archaic9000` in the wconsole window.
  From a telnet login: `WMDIR=/dev/screen; export WMDIR` first.
- Both take `-g 860x640+410+40` for the window's size and place.
- **Ctrl-Q** quits. In Windows/9000 the window's Destroy quits too.
- Archaic looks for WRP at `http://10.0.2.2:8080/`: your computer, in the kit's network (QEMU NAT).
  On another network: `archaic HOST:8080`, or set `WRP` to `HOST:8080`. No name server: give addresses as numbers.
- The 98550 screen has 8 bits and one color map for the whole screen. `archaic` (X11) shows the 216 web colors.
  `archaic9000` takes the nearest colors of the map that Windows/9000 has, and changes none of them, so the other
  windows keep their colors (pull request #3, by beario-bear).

## Building on HP-UX 7

Needs the `cc` that comes with HP-UX 7 (K&R C only), X11R3 (`/usr/lib/libX11.a`) and, for `archaic9000`, Windows/9000 and Starbase.

1. Copy these 17 files into a folder on HP-UX: `src/archaic.h`, `page.h`, `candle.h`, `main.c`, `page.c`, `html.c`, `http.c`, `gif.c`, `pic.c`,
   `update.c`, `nsock.c`, `x11.c`, `w9k.c`, `fb.c`, `fb.h`, `font6x13.h` and `mkhpux7`.
2. `sh mkhpux7`: it builds both, in about 5 s in the kit. `archaic` is about 243 KB; `archaic9000` about 564 KB
   (Starbase is linked in: HP-UX 7 has no shared libraries).
3. Test with no window (serve this folder from your computer: `python3 -m http.server 8077`):

   ```
   ./archaic -t http://10.0.2.2:8077/test/data/hn2.gif
   ./archaic9000 -t http://10.0.2.2:8077/test/data/hn2.gif
   ```

   Both end with `sum ae2b58f3`: the same as on the other systems.

## HP-UX 7: what to know

- HP-UX 7's cc is K&R only (`-DNOPROTO`). Its tables were too small for `main.c` (before `page.c`): `mkhpux7` makes them larger with `+N`
  (`+Ns`, `+Na`, `+Nd` ...), and the preprocessor's with `-Wp,-H`.
- cc defines `__hpux` and `__hp9000s300`. `mkhpux7` adds `-DHPUX7`, and `-DW9K` for the Windows/9000 build.
- X11R3: `x11.c` builds as it is (it uses only X11R2 calls).
- Windows/9000: the window is a graphics window of the window manager (`wcreate_graphics`), opened with Starbase (`gopen`).
  `w9k.c` uses anisotropic mapping and rectangular clipping: by default Starbase clips to a square
  in the middle of the window's raster, and `dcblock_write` lost the pixels left of it.
- Windows/9000: `wrecover` must come before `wautodestroy`, or the window stays on the screen after Archaic quits.
  A window left behind: `wdestroy /dev/screen/archaic`.
- Input in Windows/9000: packets (`wgskbd` mode 2, `winput_read`): keys, the buttons, mouse moves (`K_TRACK`), a new size,
  a repaint, Destroy. The input descriptor is separate from Starbase. Prev and Next scroll a page,
  the up and down arrows a quarter of the window. The native scrollbar supplies arrows and an elevator.
  Input waits on the descriptor, with a periodic size check.
- Windows/9000: non-retained windows use the software framebuffer for repaints instead of allocating
  a full-screen retained raster for each window. More than one Archaic can then run at once.
- No `printf` command, and `grep` has no `\|` (use `egrep`). The tty's erase key is `#` and its kill key `@`.
- Tested in the kit, through WRP 4.15.0: Wikipedia's HP-UX article in `archaic9000`, its HP 9000 article in `archaic`,
  in 216 colors, with clicks, typing and Page Down. On 2027-01-01, with the palette change: a colour page in
  `archaic9000` next to W9 Desktop (github.com/beario-bear/w9desktop), whose windows kept their colors.
