# Archaic on SCO XENIX 386

The parts that all systems share (Colors, Pictures, Updates, Porting ...) are in [AGENTS.md](../AGENTS.md).

![Archaic in LEMU (QEMU): SCO XENIX 386 2.3.4 with MGR on a 486 PC, showing Wikipedia's MGR article](../screenshots/lemu-xenix.png)

## Running on SCO XENIX

- **SCO XENIX System V 2.3.4** for the 386 with **MGR**, Bellcore's window system, in QEMU (LEMU, `-M isapc`, a 486).
  The user's VM (`~/VM/SCOXenix234`), not a kit yet. MGR there is the XENIX 386 port of 1990, with our patches: the Microsoft mouse, bigger screens (see the VM's README).
- Release binary: `archaic-xenix386`. Copy it with rcp or ftp as `/usr/local/bin/archaic`, then `chmod 755 /usr/local/bin/archaic`.
  Or build it on XENIX: see Building on SCO XENIX. `SYSID` is `xenix386`.
- Start MGR on the console: `startmgr` (1280 x 1024). In an MGR window, type `archaic`.
  `archaic =WxH+X+Y` first makes the window W x H inside, at X, Y.
- Archaic draws in the window it runs in. **Ctrl-Q** quits: the window gets back its text, size and place.
- Archaic looks for WRP at `http://192.168.1.10:8080/`: your computer on the LAN (`run.sh`).
  In QEMU NAT (`runs.sh`) the host is 192.168.1.1: `archaic 192.168.1.1:8080`. Elsewhere: `archaic HOST:8080`.

**Mouse and keys in MGR**

| Button or key | Does |
|---|---|
| right button | click (MGR's button 1) |
| middle button | as Archaic's right button: scroll a window. Top half of the window = up, bottom half = down |
| left button | MGR's menu (reshape, move, bury ...): MGR keeps it |
| ↑ / ↓ | scroll a quarter of the window up / down |
| Page Up / Page Down | scroll a window up / down |
| Home / End | go to the top / the end of the page |
| the scroll bar at the right | Archaic's own (see The scroll bar). MGR sends no motion: the elevator moves where the button is let go |
| reshape in MGR's menu | a new window size (see A new window size) |

## Building on SCO XENIX

The VM has the XENIX Development System (`cc`) and SCO TCP/IP 1.1 with its development files.

1. Copy `Makefile` and the folder `src` to XENIX, with rcp or ftp.
2. Build:

   ```
   make            # or: cd src; sh mkxenix
   ```

   `archaic` is about 115 KB. The build takes about 30 s: `mkxenix` waits 2 s after each file (see below).
3. Test: `./archaic -t` (no window, from any shell), then `./archaic` in an MGR window.

## SCO XENIX: what to know

| Thing | SCO XENIX VM |
|---|---|
| Computer | a PC in QEMU (LEMU, `-M isapc`): 486, 16 MB |
| Screen | QEMU's VGA (`-vga std`, Bochs VBE), 1280 x 1024, black and white |
| Window system | MGR (Bellcore), the XENIX 386 port of 1990, with our patches. The mouse: LEMU's msmouse on COM2 |
| Network | WD8003E, SCO TCP/IP 1.1 (Lachman STREAMS TCP): BSD sockets in `/lib/386/Slibsocket.a`. LAN: XENIX 192.168.1.86, your computer 192.168.1.10 |

**The compiler and the system**

- `cc` defines `M_XENIX` and `M_I386` (not `unix`, not `i386`, not `__STDC__`). It takes no prototypes: `-DNOPROTO`.
  File names are 14 characters at most.
- `cc` names each static function with the time after it, in seconds (`text6b0fe4c9`).
  Two files compiled in the same second clash at the link when both have a static `text()`.
  So `mkxenix` compiles each file in a cc of its own, 2 s apart.
- A `cc` bug: `d[0] & ~(m >> dx) | v >> dx` (two shifts by one variable) left `d[0]` at 0.
  `mgr.c`'s `bitrow()` has one shift by a variable in each statement.
- No `rename()`: `NORENAME`.
- `uname -s` is `XENIX`: `make` runs `mkxenix`.

**The network (nsock.c)**

- `netinet/in.h` makes `htons()` a macro that does nothing unless `i386` is defined, and `cc` defines only `M_I386`.
  So `nsock.c` has its own `htons()` for XENIX.
- The TCP errno names (`EINPROGRESS`, `ECONNREFUSED` ...) are in `sys/errno.tcp.h`, which `errno.h` takes only with `LAI_TCP`.
- A connect with `FIONBIO` says `EWOULDBLOCK`, then `select()` never says the socket can write, and it never connects
  (a second connect: `EPROTO`). So on XENIX the connect waits (`BLOCKCONN`), at most `CWAIT` seconds (`alarm()`).
  The window is not drawn meanwhile. The kernel then may print `soreceive: unexpected T_primitive 12`.
- `select()` fails on a pipe (rsh's standard input): `g_fd()` is -1 when there is no window (`-t`).

**MGR (mgr.c)**

An MGR window is a terminal: Archaic talks to MGR with escape codes on its standard input and output
(`ESC numbers letter`, MGR's `lib/window.h`). The tty is raw: no `ICRNL`, `IXON`, `OPOST`, `ICANON`, `ECHO`, `ISIG`.

| What | How |
|---|---|
| Is it MGR? | `ESC 7 I` (G_SYSTEM): `host W H border depth bits` (the border is 5). No answer in 2 s: not MGR |
| The window's size | `ESC 4 I` (G_COORDS): `x y w h`, the outside's place and the inside's size |
| Modes | `ESC 7 S` (M_ABS: pixels), `ESC 3 S` (M_BACKGROUND: a covered window is drawn too), `ESC 1 s` (not white on black) |
| Pixels | `ESC w,h,x,y,n D` and n bytes: a bitmap, rows of 16-bit words, the high bit of the first byte on the left, drawn with the raster op (`ESC op b`) |
| Polarity | on XENIX's VGA a 1 is lit (white). Archaic's 1 is black: its bitmaps go with op 3 (~SRC) |
| A scroll | `ESC xd,yd,w,h,xs,ys b` with op 12 (SRC): MGR moves the pixels in the window |
| Events | `ESC n,len e text`: MGR sends the text for event n. Archaic's texts are `\001`, a letter, `%p` (the place), `\n` |
| The cursor | `ESC 9 h`: none. `ESC 0 h` at the end |
| Push, pop | `ESC 751 P` at the start: menus, events, font, cursor, place, contents, flags, text region. `ESC p` at the end |

- **MGR's bug**: after a bitmap's n bytes, MGR writes a 0 byte at `snarf[n]`: one byte past the bitmap's buffer
  (`put_window.c`, W_TEXT). That breaks MGR's heap, and MGR hangs.
  So each row Archaic sends ends in a byte of padding (the width is 8 mod 16), and it sends n - 1 bytes:
  the 0 lands in the last row's padding.
  The XENIX VM's MGR has the fix since 2026-12-02 (osarchive `xenixmgr-msmouse`). Archaic keeps the padding for other MGRs.
- MGR's default raster op is BIT_SET (15): Archaic sets the op before each kind of drawing.
- The events: button 1 (MGR's right button) down `\001d x y`, up `\001u x y`; button 2 (middle) `\001m`, `\001v`;
  reshape `\001s` (then Archaic asks G_COORDS again); redraw `\001r` (Archaic sends all its pixels again).
  With M_ABS, `%p` counts from the window's outside: Archaic takes off the border (5).
- The left button is always MGR's own menu. MGR sends no events for motion.
- Keys come as the console sends them: ↑ `ESC [ A`, ↓ `ESC [ B`, Page Up `ESC [ I`, Page Down `ESC [ G`,
  Home `ESC [ H`, End `ESC [ F`. Esc alone is a key once nothing has followed it for 1/10 s.
- MGR reads a window's tty only while the window is in front, or has M_BACKGROUND.
- Archaic keeps the window's pixels in memory and sends only what changed (up to 6 parts), in bitmaps of 8 KB at most.
- Never start a test program from rsh on an MGR window's tty (`/dev/ttypN`): at rsh's end the hangup kills the window's processes, and MGR hung.
  Type the command into the window (in the VM: lemu `type-text`).

## Tests (2026-12-02)

On a copy of the VM's disk (snap/07), headless, QEMU NAT with the host at 192.168.1.10:

- `archaic -t`: WRP's page.
- In MGR at 1280 x 1024: WRP's page and Wikipedia. Clicks on links and the address box; ↑, ↓, Page Down and the middle button scroll; Ctrl-Q gives back the text.
- `=700x500+60+60`: the window is reshaped, and back at the end. Reshape in MGR's menu: Archaic draws the new size.
- `make` on XENIX. No MGR hang or crash.
- Not tested: the redraw event, a covered window (bury).
