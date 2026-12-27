# Archaic in a terminal with sixel graphics

The parts that all systems share (Colors, Pictures, Updates, Porting ...) are in [AGENTS.md](../AGENTS.md).

A terminal with sixel graphics shows pictures: a DEC VT340, DECterm, `xterm -ti vt340`, and newer emulators.
There are two ways to browse on one:

| Way | What runs where |
|---|---|
| `archaic-sixel` (`src/sixel.c`) | Archaic on a Unix computer. The terminal is its tty: telnet, rlogin, ssh or a serial line |
| WRP's sixel server (`wrp -sixel :2323`) | only the terminal: `telnet HOST 2323`. It shows WRP's live browser (the VNC mode), not Archaic. See the end of this file |

## Terminals

| Terminal | What Archaic finds | What it does |
|---|---|---|
| DEC VT340 | DA1 with 3 (ReGIS) and 4 (sixel), no answers to xterm's questions | 80 x 24 cells of 10 x 20: a window of 800 x 460, 16 colors. Only the text rows that changed. Ctrl-P to click |
| VT240 (DA1 class 62) | 4 registers, 800 x 240 | black and white, cells of 10 x 10 |
| DECterm (`dxterm`: Ultrix, VMS, OSF/1) | DA2 28, DA1 with 3 and 4. Its size in pixels (TIOCGWINSZ) is all of its window, with the menu bar | the cell's height measured (see How it works), the width from TIOCGWINSZ: 8 x 15 on Ultrix 4.5. 16 colors, Ctrl-P to click |
| `xterm -ti vt340` | it answers CSI 14, 16, 18 t, XTSMGRAPHICS (1024 registers), DECRQM 1016 | the window's size, 216 colors, the mouse in pixels |
| other emulators (mlterm, foot, WezTerm, Windows Terminal ...) | as xterm, if they answer | as xterm |
| a terminal with no 4 in DA1 (plain xterm, a VT220) | | no window: `archaic: the terminal has no sixel graphics` (`ARCHAIC_SIXEL=1`: it tries anyway) |

Tested: `xterm -ti vt340` (patch 407, under Xvfb), DECterm on Ultrix 4.5 (UWS V4.5, in gxemul: a page,
Ctrl-P and a click, typing, a link, Page Down, Ctrl-D), and `test/sixterm.py` as xterm, as a VT340 and as DECterm.
Not tested on a real VT340, DECterm on VMS, or other emulators.

## Running

- Start it in the terminal: `archaic-sixel [url]` (or `archaic`, as you installed it).
- xterm: `xterm -ti vt340`. xterm's default terminal has no sixel.
- DECterm: open one (Ultrix: Session Manager, Applications, DECterm), then `archaic-sixel HOST:8080` in it.
- A VT340 on a serial line: log in on that port, 9600 or 19200 baud, with XON/XOFF on (`stty ixon`).
  The VT340 stops the line with XOFF when its buffer is full. Through a terminal server: telnet from it.
- The window is the terminal's text, less the last row: an image in the last row would scroll the screen.
  The last row says the keys: `Archaic: ^D quit  ^L redraw  ^P point and click`.
  `=WxH` makes the window smaller, not larger.
- Standard error goes to `/dev/null` while the screen is Archaic's, if it is the terminal. For `-v`: `archaic-sixel -v 2>log`.

| Key or button | Does |
|---|---|
| Ctrl-D, Ctrl-C | quit. The screen is cleared, the cursor and the tty's modes come back. Ctrl-Q is XON while the line uses XON/XOFF |
| Ctrl-L | draw all of the screen again |
| Ctrl-P | a terminal with ReGIS (a VT340): ReGIS's cross. The mouse or the arrows move it. A mouse button or a key clicks there; Esc: no click. The middle and right buttons are Archaic's (the right one scrolls) |
| ↑ ↓, Prev Screen and Next Screen (Page Up, Page Down), Find and Select (Home, End) | scroll |
| the mouse (xterm) | left: click; right: scroll a window; the wheel; drag the scroll bar's elevator |
| the other keys | as Archaic's own (see Mouse and keys in AGENTS.md). UTF-8 letters come as Latin-1 |

Colors: as many as the terminal's registers. `ARCHAIC_COLORS=2`, `16` or `256` sets them.

| Registers | Colors | WRP's C |
|---|---|---|
| 256 or more (xterm: 1024) | the 216 web colors | 216n: exactly these colors |
| 16 (a VT340) | the CGA's 16 | 16d. WRP's 16 colors are a median cut of each picture: each pixel gets the nearest CGA color |
| fewer | black and white | 2p |

## How it works

- Archaic draws into fb.c's screen in memory. `g_flush` compares it with a copy of what the terminal shows.
  Each run of text rows that changed becomes one sixel image, as wide as its changes (on whole cells),
  placed with CUP. A click and a key in a text field: about 300 bytes.
- The image: `ESC P 9;1;0 q "1;1;W;H` (square pixels; a pixel that no color sets stays as it is).
  Each band of 6 rows: its most common color fills it in one run (`!W~`), then the other colors.
- Registers: 0 is white, 7 black. A VT340 shares its registers with its text: its background is 0,
  its letters 7. So the last row is black on white. DECterm shares them too (its letters are 0, its background 7).
  A VT340 and DECterm get the colors once (Ctrl-L: again), and their own color table again at the end:
  the one they gave at the start (DECRQTSR, `CSI 2 ; 2 $ u`), else a VT340's colors.
  An emulator gets the colors that each image uses: xterm's images each have their own registers.
- The questions at the start: DA2 and DA1, then xterm's (CSI 14, 16, 18 t, XTSMGRAPHICS, DECRQM 1016),
  then a VT340's color table. DECterm (DA2 28) gets none of xterm's: it takes `CSI 18 t` as DECSLPP,
  and makes its window 18 lines high.
- DECterm's cell: its size in pixels is its whole window, so the height from it is wrong (16, not 15).
  After a sixel image DECterm's cursor is on the row of the pixel under the last band of 6.
  So Archaic sends empty images from row 1 and asks where the cursor is (CPR, `CSI 6 n`): two images give the height.
  Again after a new size.
- DECterm's ReGIS is its text, at one scale from its height: `[0,0][799,479]` is not its pixels.
  For Ctrl-P Archaic sets them (`S(A[0,0][639,359])`), so the cross says where in pixels.
- After each update a DSR (`CSI 5 n`). The next update goes after its answer (60 s at most):
  a slow line gets the newest screen, never a queue of old ones.
- xterm keeps only its last 16 images: on an expose it draws only those.
  So after more than 8 images, once the screen has been still for 1 s, an emulator gets all of it as one image.
- A new size of the text (SIGWINCH, from xterm, telnet or ssh): a new window, as large.
- The scroll: fb.c's `g_copy` moves the pixels in memory. The terminal gets the changed rows: all of the frame.

## Measured

`test/sixterm.py` as a VT340 (800 x 460), WRP 4.14.5, no line delay.
At 9600 baud a VT340 gets about 960 bytes a second.

| Page | Colors | The page | Page Down |
|---|---|---|---|
| Hacker News | 16 | 31 KB | 26 KB (27 s at 9600 baud) |
| Hacker News | 2 (2p) | 23 KB | 18 KB |
| Wikipedia, VT320 | 16 | 49 KB | 30 KB |
| Wikipedia, VT320 | 2 (2p) | 18 KB | 16 KB |

The test page of `run.sh` (640 x 400 in xterm, 216 colors): 23 KB.

## Building

- macOS, Linux, BSD: `make sixel`: `./archaic-sixel`. It needs only a C compiler.
- Ultrix 4: `sh mkultrix sixel`: `archaic-sixel`, 325 KB, with Ultrix's cc, no X11 (see `ports/ultrix4.md`).
- Another old Unix: `cc -DSIXEL -o archaic main.c page.c html.c http.c gif.c pic.c update.c fb.c sixel.c nsock.c`,
  with the system's flags and network libraries from its script in `src`.
  `-DTERMIO`: System V's `termio`, for a system with no `termios`.
  It needs `select()` and `gettimeofday()`.
- `-DSIXEL`: no `SYSID`, so no updates. The release's file for the system is its build for the window system.

## Tests

`test/run.sh` 12, with `test/sixterm.py`: a terminal on a pty. It answers as xterm, as a VT340, as DECterm,
or as a terminal with no sixel, and decodes the images. The screen must be exactly archaic-headless's, through the same colors.

## Known limits

- A scroll sends all of the frame: 16 to 30 KB on a VT340, 17 to 32 s at 9600 baud.
  The terminal's own scroll (DECSTBM) moves whole text rows of 20 pixels; Archaic's scrolls are not whole rows.
- A real VT340 has no xterm mouse: Ctrl-P for each click. Tab and Return work with no mouse.
- With 16 registers, the colors of photos are near, not the same (see Colors).

## WRP's sixel server

A WRP with `sixel.go` (not released yet) has a telnet server for sixel terminals: `wrp -sixel :2323`.
It shows WRP's live browser, the same one as its VNC server, with no Archaic.

- From the terminal: `telnet HOST 2323`. One terminal at a time is the use it is made for.
- `-sixelc auto|2|16|216`: the colors (auto: as the terminal's registers).
- Keys: Ctrl-L the address, Ctrl-K the colors, Ctrl-P point and click (ReGIS), Ctrl-D quit.
  The other keys and the mouse go to the browser. Tab and Return go from link to link with no mouse.
- The last row is a status line. The details are at the top of WRP's `sixel.go`.
