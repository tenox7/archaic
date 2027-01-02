# Archaic on QNX 4 with Photon

The parts that all systems share (Colors, Pictures, Updates, Porting ...) are in [AGENTS.md](../AGENTS.md).

![Archaic in LEMU (QEMU): QNX 4.25 with Photon 1.14 on a Pentium III PC, 1280 x 1024, showing Wikipedia's QNX article](../screenshots/lemu-qnx4.png)

## Running on QNX 4

- **QNX 4.25** (QNX Software Systems, the 2011 CD) with **Photon 1.14** and TCP/IP 5.10,
  in QEMU (LEMU, `-M pc`, a Pentium III with VMware SVGA II at 1280 x 1024 in 32 bits). The kit `qnx425x86-lemu`.
- Copy `archaic` as `/usr/local/bin/archaic` (on the `PATH`). In a Pterm, type `archaic &`.
  `archaic =WxH+X+Y` sets the window's size and place (default: 800 x 600).
  From a telnet session it opens on Photon's screen too.
- **Ctrl-Q**, or Close in the window's menu, quits.
- Archaic looks for WRP at `http://10.0.2.2:8080/`: your computer in QEMU's NAT. Elsewhere: `archaic HOST:8080`.
- System name for the updates: `qnx4` (the release's file `archaic-qnx4`).

| Button or key | Does |
|---|---|
| left button | click (Photon's SELECT) |
| right button | scroll a window: top half up, bottom half down (Photon's MENU) |
| ↑ ↓, Page Up, Page Down, Home, End | scroll |
| Ctrl-U, Esc, Tab, Return, Backspace, Delete | as on the other systems |
| the window's frame | a new size: the page is laid out again |

## Building on QNX 4

It needs Watcom C 10.6 (`cc`), Photon's library and headers (`photon3r.lib`, in the Photon development kit)
and TCP/IP's (`socket3r.lib`, the TCP/IP toolkit). The kit has all three.

1. Copy `src` to QNX. NFS works: `NFSfsys -B 1024 &`, then `mount_nfs -w HOST:/PATH /mnt`.
   Without `-B 1024` the writes fail. A write to NFS can say `Input/output error` and still be good: check with `cksum`.
2. Build: `sh mkqnx4`. It takes 8 s in LEMU. `archaic` is about 260 KB.

## QNX 4: what to know

| Thing | QNX 4.25 VM |
|---|---|
| Computer | a PC in QEMU (LEMU, `-M pc`): Pentium III, 256 MB |
| Screen | VMware SVGA II (`Pg.vmware`), 1280 x 1024 in 32 bits |
| Window system | Photon 1.14, the window manager `pwm` |
| Network | AMD PCnet (`Net.ether2100`), TCP/IP 5.10. QEMU NAT: QNX 10.0.2.15 by DHCP, your computer 10.0.2.2 |

**The compiler**

- Watcom C 10.6, 32-bit flat: `int` is 32 bits. `QNX4` names the system (`mkqnx4`). `-N 64k`: a stack of 64 KB.
- `fd_set` is in `<sys/select.h>`. `getsockopt()` takes an `int *`.

**Photon (photon.c)**

- A `PtWindow` with one `PtRaw` widget, anchored on all four sides. `fb.c` keeps the screen in memory.
  The pixels go as `Pg_IMAGE_DIRECT_8888`: the same as `fb.c`'s 0xRRGGBB. Photon makes the screen's colors:
  millions, so Archaic takes WRP's own colors (216n by default).
- `PtFlush()` does not draw a damaged widget: the damage waits for the next Photon event.
  So `g_flush` draws the changed rectangle itself, on the window's region (`PgSetRegion(PtWidgetRid(win))`).
  The raw widget's draw function draws what Photon asks for again (uncovered, moved).
- `PgDrawImage` draws nothing of an image with rows of 4 KB or more (1024 pixels), and on QNX 6.0 a row that
  does not fit in the 4 KB draw buffer next to Photon's own state makes it try again without end.
  `blit` copies pieces of at most 500 x 8 pixels into a buffer.
- `blit` keeps a copy of what the screen has (`shown`) and sends only the pixels that changed. Before, each turn of
  the wheel in the status line drew the whole window again. After a new window size, and after each event of the
  window manager, all is drawn once (`again`): what went to a window that was not open yet is lost.
- A `PtWindow` grows to hold its children: the window could get bigger, never smaller.
  `Pt_ARG_RESIZE_FLAGS` 0 lets it get smaller. `Pt_CB_RESIZE` gives the new size.
- Events: `PhEventPeek()` arms nothing, so while Archaic only looked, no event came. `g_event` arms Photon's proxy
  (`PhEventArm`), receives it (`Creceive`, or `Receive` to wait), gets the event (`PhEventRead`) and gives it to
  `PtEventHandler`. Photon has no file to wait on: `g_fd()` is -1.
- Each click also gives phantom releases (`Ph_EV_RELEASE_PHANTOM`, `Ph_EV_RELEASE_ENDCLICK`). A phantom ended a drag
  of the scroll bar: only `Ph_EV_RELEASE_REAL` is a release.
- Ctrl with a letter comes with no key symbol (`Pk_KF_Sym_Valid` off): the letter is the key's cap (`key_cap`).
- The title is UTF-8. Close in the window's menu comes as `Ph_WM_CLOSE` (`Pt_ARG_WINDOW_NOTIFY_FLAGS`).

**Tested** in LEMU, on a copy of the QNX 4.25 VM's disk: Wikipedia's QNX article, typing in the address box and Ctrl-U,
a click on a link, Page Down, Home, End, the right button, a drag of the scroll bar, the window made bigger
and smaller, Close and Ctrl-Q.
