# Archaic on QNX 2 with QNX Windows

The parts that all systems share (Colors, Pictures, Updates, Porting ...) are in [AGENTS.md](../AGENTS.md).

![Archaic in LEMU (QEMU): QNX 2.21 with QNX Windows on a 486 PC, showing Wikipedia's QNX article in 216 colors](../screenshots/lemu-qnx2.png)

## Running on QNX 2

- **QNX 2.21** (Quantum Software Systems) with **QNX Windows 2.3.5** and the TCP/IP package (SpiderTCP),
  in QEMU (LEMU, `-M pc`, a 486 with an IBM 8514/A). The user's VM (`~/VM/QNX2LEMU`), and the kit `qnx221x86-lemu`.
- **QNX 2.15C** too, with the same QNX Windows and SpiderTCP: the same program (the kit `qnx215x86-lemu`).
- Copy the release's file `archaic-qnx2` as `/cmds/archaic`. Start TCP/IP and QNX Windows (the VM: `net`, then `win`).
- To have it in the Programs menu, add two lines to `/windows/apps/Olwm/olwm.list`: the name, then `/cmds/archaic`.
  In a Shell window, type `archaic`. `archaic =WxH+X+Y` sets the window's size and place (default: 800 x 600).
- **Ctrl-Q**, Quit in the window's menu, or Ctrl-C in the shell quits.
- Archaic looks for WRP at `http://10.0.2.2:8080/`: your computer in QEMU's NAT. Elsewhere: `archaic HOST:8080`.
- No system name for the updates yet (`SYSID`): copy a new `archaic` by hand.

| Button or key | Does |
|---|---|
| left button | click (QNX Windows' SELECT) |
| middle and right button | scroll a window: top half up, bottom half down |
| ↑ ↓, Page Up, Page Down, Home, End | scroll |
| Close in the window's menu, or the button at the left of the title | an icon. Double-click it: the window is back |
| Full Size in the window's menu | the whole screen (tested: 2048 x 1536) |

## Building on QNX 2

It needs C86 Plus (`cq`, `carole`) and QNX Windows' C library (`/windows/CIlib`, `/windows/lib`).

1. On your computer, assemble the start code: `cd src; nasm -f obj -o qnx0.obj qnx0.asm`.
2. Copy `src` to QNX, with the folder `src/qnx2`. A floppy works: QNX 2 has its own file system,
   and `tools/qnx2fs.py` reads and writes it. `-t` changes the line ends (see below):

   ```
   python3 tools/qnx2fs.py put FLOPPY.img src/main.c /main.c -t
   python3 tools/qnx2fs.py put FLOPPY.img src/qnx0.obj /qnx0.obj
   ```

   The image must have a QNX file system already (QNX: `fdformat`, `dinit`).
   On QNX: `cp 1:/*.* /user/dev/archaic`. `*.*` takes only names with a dot: copy `mkqnx2` by its name.
3. Build: `sh mkqnx2`. It takes 20 s in LEMU. `archaic` is about 330 KB.

`src/qnx2/` has the four headers (`stdio.h`, `stdlib.h`, `limits.h`, `time.h`) that go with `qnxlib.c`.

## QNX 2: what to know

| Thing | QNX 2.21 VM |
|---|---|
| Computer | a PC in QEMU (LEMU, `-M pc`): 486, 16 MB. Archaic takes about 4 MB with a page |
| Screen | IBM 8514/A (LEMU's `ibm8514`), up to 2048 x 1536 in 256 colors |
| Window system | QNX Windows 2.3.5 (Open Look). Before Photon |
| Network | WD8003E, SpiderTCP. QEMU NAT: QNX 10.0.2.15, your computer 10.0.2.2 |

**The compiler**

- A 286 program: 16-bit `int`, large model (`-AL`). `QNX2` names the system (`mkqnx2`).
- The C library for the large model (`cliblfd`) is not on the VM's disk. `qnxlib.c` and `qnx0.asm` have what
  Archaic and `qwl.lib` call: kernel calls (int 70h), files, `malloc()`, `printf()`, long division.
- All near data must fit in 64 KB: big tables are `BIGTAB` (far). Each file's code too: `-Os -G2`, and `-SSd` for `main.c`.
- `'\n'` is 036 (RS), QNX 2's line end, in files and in the compiler. In HTTP a line ends with 012: `LF`.
- `int` is too small for the difference of two places in a block of more than 32 KB: `PDIFF`.
- `int` is too small for places on a long page: use `long` (`ih`, `oy`). virtuallyfun.com has 100,000 rows.
- One block of memory is 64 KB at most. So a slice of the tall picture has at most `SLICEMAX` bytes,
  and Archaic keeps more of them (`NSLICE`).
- The code of one file is 64 KB at most: else `cq` says `Code segment possibly exceeds 64K`.
  `main.c` was full, so it is two files now: `main.c` has 43 KB of code, `page.c` 23 KB.
  The sizes: `carole -march.map ...` writes a map, `MAIN_TEXT` and `PAGE_TEXT` are their lines.

**The network (nqnx2.c)**

- The package's `libsocket` is for the small data model. So `nqnx2.c` sends messages to the server itself (the task `STCP`).
- `attach()` of a port gives its old owner: 0 is free.

**QNX Windows (qnxwin.c)**

- Archaic draws right on the screen (the option `!`): the server keeps no elements, and says `EXPOSED` to draw again.
- Places are in tips. A pixel is `H_TPP` tips across and `V_TPP` down (11 at 2048 x 1536).
- A click comes only with `S`, `M` and `A` in the pane's options, the arrows only with `x`.
- Invert: `DrawRect` with `!X` and the color `WHITE`. With `BLACK` it does nothing (its number less 1 is 0).
- Colors: the server's table has 255, and all have a name (`/windows/config/colors.cfg`). It has few grays.
  At the first color picture Archaic sets 40 to 255 to the 216 web colors, and at its end back.
  Meanwhile, other programs that use these names show other colors.
  When Archaic is killed (`slay`), they stay so until QNX Windows starts again.
- `ScreenColor()` takes 0 to 10000, in the screen's 64 steps.
- Never open `$tty0` for reading. When the menu starts Archaic, that takes the keys from the server's `screen_key`,
  and the keyboard of the whole desktop is dead. To open it for writing is harmless. See `qstart()` in `qnxlib.c`.
- Ctrl-C does not wake `GetEvent()`. So Archaic waits in steps of 50 ms, and looks for it in `Exc_pending`.

## Tests

- 2026-12-23, in LEMU: the page in 216 colors and in black and white (`-c 2`), typing, links, Back, the menus,
  zoom, the scroll bar, the keys, a window that was covered, a new size, Full Size, icon and back,
  two Archaics at once, 25 pages of scrolling with no memory lost, the server's colors the same after the end.
- The same day: a start from the menu, with and without WRP (the keyboard works after it), and a page of 100,335 rows
  (top, End, Home).
- The same day, live updates: a page with a clock (0.6 KB/s), typing into the page, a menu of the page, the button off and on,
  scrolling, 216 colors and black and white, windows of 800 x 600 and 1600 x 1200, Ctrl-Q during an update.
- Not tested: a real PC, other screens (VGA, EGA), a network card on a LAN.
