# Archaic on QNX 6 with Photon

The parts that all systems share (Colors, Pictures, Updates, Porting ...) are in [AGENTS.md](../AGENTS.md).
Photon itself (the window, the drawing, the keys, the mouse) is as on QNX 4: see [qnx4.md](qnx4.md).

![Archaic in LEMU (QEMU): QNX 6.5 with Photon on a Pentium III PC, 1280 x 1024, showing Wikipedia's QNX article](../screenshots/lemu-qnx6.png)

## Running on QNX 6

- **QNX 6.0, 6.1, 6.2.1, 6.3.2, 6.4.0, 6.4.1 and 6.5.0** (Intel), in QEMU (LEMU). The kits `qnx60x86-lemu` to `qnx650x86-lemu` have it.
- Two programs:

| QNX | File of the release | Libraries |
|---|---|---|
| 6.0 | `archaic-qnx60` | `libph.so.1`, `libc.so.1` |
| 6.1 to 6.5 | `archaic-qnx6` | `libph.so.2`, `libc.so.2` (the later systems still have them) |

- Copy it as `/usr/local/bin/archaic` and make it executable. In a terminal, type `archaic &`.
  `archaic =WxH+X+Y` sets the window's size and place (default: 800 x 600).
  From a telnet session it opens on Photon's screen too.
- **Ctrl-Q**, or Close in the window's menu, quits.
- Archaic looks for WRP at `http://10.0.2.2:8080/`: your computer in QEMU's NAT. Elsewhere: `archaic HOST:8080`.
- System names for the updates: `qnx60` and `qnx6`.
- The buttons and keys are the same as on [QNX 4](qnx4.md).

## Building on QNX 6

It needs QNX's gcc and Photon's headers. 6.0 and 6.1 have both (gcc 2.95.2).

1. Copy `src` to QNX. NFS works: `fs-nfs2 HOST:/PATH /mnt`. A copy to NFS can go wrong: check with `cmp`.
2. Build: `sh mkqnx6`. It takes about 10 s in LEMU. `archaic` is about 100 KB.

Build on 6.0 for 6.0, and on 6.1 for all later ones. A build on 6.5 works too (gcc 4.4.2), but runs on 6.4 and later only.

## QNX 6: what to know

- `QNX6` names the system (`mkqnx6`), `QNX60` is 6.0. The compiler sets `__QNXNTO__`, also in `photon.c`, which QNX 4 uses too.
- **Events:** no proxy and no `Receive` as on QNX 4. `PhEventPeek()` looks, `PhEventNext()` waits. Both give
  `Ph_RESIZE_MSG` when the event is larger than the buffer: `photon()` makes the buffer larger and asks again.
- **6.0 has no `SO_ERROR`:** `getsockopt()` says `EOPNOTSUPP` (error 103) after a connect with `FIONBIO`.
  There a second `connect()` tells how the first went: `EISCONN` is good.
- `fd_set` is in `<sys/select.h>`, as on QNX 4.
- **The window opens late** on 6.3 and 6.4: the first drawing is lost and no expose comes. `handle()` sees the window
  manager's events (`Ph_EV_WM`), and all is drawn again.
- 6.1's shelf has a "Pointer Cam" that copies all drawing under the pointer: with it a whole window takes 2.6 s, without it 0.4 s.
  Take it out of the shelf (the kit has done that).

**Tested** in LEMU on copies of the kits' disks, at 1280 x 1024 in 32-bit color, on all seven versions: Wikipedia's QNX article,
typing an address, Page Down, a window as large as the desktop. On 6.1 also links, Back, the scroll bar, a covered window and Ctrl-Q.
