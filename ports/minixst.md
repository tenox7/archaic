# Archaic on MINIX 2.0 (Atari ST), in MGR

The parts that all systems share (Colors, Pictures, Updates, Porting ...) are in [AGENTS.md](../AGENTS.md).
MGR's own details (escape codes, events) are in [xenix.md](xenix.md): the same `mgr.c`.

![Archaic in Hatari: MINIX 2.0.2 with MGR on an Atari Mega STE, showing Wikipedia's Minix article](../screenshots/hatari-minix.png)

## Running on MINIX

- **MINIX 2.0.2** for the Atari ST with **MGR 0.69**, in Hatari (a Mega STE: 68000, 4 MB, 640 x 400, black and white).
  The kit `atarist-minix20-hatari` has all of it: `/usr/local/bin/archaic`, the source in `/usr/local/src/archaic`.
- The network is SLIP on the serial port: Hatari's `--rs232-net slip`, 19200 baud (about 1.5 KB/s).
  `--nat-loopback on` lets MINIX reach WRP on `127.0.0.1` of your computer.
- Start WRP on your computer. On MINIX: log in on the screen, `mgr`, then in the window: `archaic`.
  WRP's default address is `http://10.0.2.2:8080/`: port 8080 of your computer. Another one: `archaic HOST:PORT`.
- Archaic takes the whole screen. `archaic =500x300+20+40` makes the window 500 x 300 inside, at 20, 40.
  **Ctrl-Q** quits: the window gets back its text, size and place.
- The system name is `minixst`. The release has no file for it: build it on MINIX.

| Button or key | Does |
|---|---|
| right button | click (MGR's button 1) |
| left and right button together | as Archaic's right button: scroll a window. Top half of the window = up, bottom half = down |
| left button | MGR's menu (stretch, move, bury ...): MGR keeps it |
| ↑ / ↓ | scroll a quarter of the window |
| Space / Insert, b | scroll a window down / up (Space and b: when no box has the keyboard) |
| Clr Home / Shift + Clr Home | go to the top / the end of the page |

## Building on MINIX

It needs gcc (the kit has it: gcc for the 68000, with 32-bit `int`). Not in MGR: gcc needs the memory.

```
cd /usr/local/src/archaic
sh mkminixst
cp archaic /usr/local/bin
```

About 5 minutes on a 32 MHz Mega STE, 43 s with Hatari's fast forward. `archaic` is 126 KB.
`chmem =400000` gives it memory for its stack and `malloc()`.

## MINIX: what to know

**The network (`nminix.c`)**

- No sockets and no `select()`. TCP is the device `/dev/tcp`: `NWIOSTCPCONF`, then `NWIOTCPCONN`
  (it waits: `alarm()` ends it after 20 s). `gethostbyname()` is in the library.
- `O_NONBLOCK` (by `fcntl()`) works on `/dev/tcp`: a read with no data gives `EAGAIN`.
- To wait, Archaic waits for the keyboard with a time limit (`mgr_wait()`), then reads again:
  50 ms, or 250 ms after 1 s with no data. 50 ms all the time took 25 % of the CPU.
- A read gets its data when it is full or at a TCP PSH. Hatari's network sets PSH on all it sends.

**The screen (`mgr.c`, `MINIXST`)**

- Waiting with a time limit: the ioctl `MSIOWAIT` (`<sys/mouse.h>`), made for the MGR port. It is in the kernel of the kit.
- MGR 0.69: `ESC w,h,x,y,1,n D` has one number more than the MGR of 1990 (the depth, before n).
  The rows of a bitmap are whole bytes, not 16-bit words. A 1 is black (op 12, SRC). No byte of padding.
- `struct termios` has another size in gcc than in the kernel (`speed_t` is `unsigned int`: 4 bytes in gcc, 2 in the kernel).
  So `c_cc[VMIN]` of gcc is at the wrong place: `VMIN` stays 1, and a read with no input waits for a key.
  Archaic asks `MSIOWAIT` before each read. The other fields are right.
- MGR in the kit is faster with bitmaps since 2026-12-28 (it reads 1024 bytes at a time, not 127):
  a picture of 632 x 330 takes 2 s, not 7 s.

**Speed** (68000 at 16 MHz)

| What | Time |
|---|---|
| `archaic -t` with `hn2.gif` (11 KB: 256 colors in its table; it loads it twice) | 26 s, 13.5 s of it the CPU |
| the same picture as ABM (9 KB) | 13 s, 1.7 s of it the CPU. Archaic's picture test chooses ABM |
| unixzoo.com or Wikipedia: Return to the first picture | about 25 s |
| scroll a window | about 10 s |

## Tests (2026-12-28)

On a copy of the disk, in Hatari 2.7 (tenox7's), Mega STE 16 MHz:

- `archaic -t`: the test pictures (GIF, ABM, ABM3) have the same sums as on macOS. WRP's page.
- In MGR: WRP's page, unixzoo.com, Wikipedia. Links, Back, the address box, typing in a page's search box with live updates,
  the keys, both buttons together, `=618x346+6+38`, MGR's redraw and stretch, Ctrl-Q.
- No WRP: "connection refused" at once.
- Not tested: a real Atari, MINIX 2.0.4 (it has no MGR), a covered window.
