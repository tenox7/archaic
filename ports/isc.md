# Archaic on INTERACTIVE UNIX

The parts that all systems share (Colors, Pictures, Updates, Porting ...) are in [AGENTS.md](../AGENTS.md).

## Running on INTERACTIVE UNIX

- **INTERACTIVE UNIX System V/386 Release 3.2 Version 2.2** (Interactive Systems Corporation, 1990)
  with INTERACTIVE X11 1.1 (X11R3) and TCP/IP 1.2, in QEMU (LEMU, `-M isapc`, a 486).
  The user's VM (`~/VM/INTERACTIVEUNIX/IX22`), not a kit yet.
- Release binary: `archaic-isc`. Copy it as `/usr/bin/X11/archaic`, then `chmod 755 /usr/bin/X11/archaic`.
  Xlib and the network library are linked in: it needs no shared library.
  Or build it there: see Building on INTERACTIVE UNIX.
- Start X (`startx` on the console). In an xterm, type `archaic &`.
- **Ctrl-Q** quits.
- Archaic looks for WRP at `http://192.168.1.10:8080/`: your computer, on the LAN and in QEMU's NAT
  (the NAT reaches the host's LAN address). Elsewhere: `archaic HOST:8080`, or set `WRP` to `HOST:8080`.
- Two of ISC's X servers work in LEMU:
  - Xvga, display type `ORVGAni` (Orchid ProDesigner, Tseng ET3000): 1024 x 768 in 16 colors.
    LEMU: `-vga none -device et3000`.
  - Xlvp (Sigma Designs LaserView Plus): 1664 x 1200, black and white, on a screen of its own.
    LEMU: `-device laserview` (QEMU console 1).

## Building on INTERACTIVE UNIX

It needs the Software Development System (`cc`), the X11 development set (`/usr/include/X11`,
`/usr/lib/libX11.a`) and TCP/IP (`/usr/lib/libinet.a`, `/usr/include/netinet`).

1. Copy `Makefile` and the folder `src` to INTERACTIVE UNIX. The VM's TCP/IP 1.2 has `rshd` and `ftpd`,
   but no `rcp` or `ftp`: copy from your computer, with rcp to the VM (QEMU NAT: forward a host port to 514).
2. Build:

   ```
   make            # or: cd src; sh mkisc
   ```

   `archaic` is about 456 KB.
3. Test: `./archaic` in an xterm.

## INTERACTIVE UNIX: what to know

| Thing | INTERACTIVE UNIX 2.2 VM |
|---|---|
| Computer | a PC AT in QEMU (LEMU, `-M isapc`): 486, 16 MB |
| Screen | ET3000, 1024 x 768 in 16 colors (Xvga `ORVGAni`), or LaserView Plus, 1664 x 1200 (Xlvp) |
| Window system | INTERACTIVE X11 1.1 (X11R3), `uwm`; the 2.2 kit's `startx`: mwm and Looking Glass |
| Network | WD8003E, ISC TCP/IP 1.2 (BSD sockets in `libinet.a`). QEMU NAT |

- `SYSID` is `isc` (`ISC`, set by `mkisc`).
- `cc` is ISC's pcc, not ANSI: `-DNOPROTO`. It defines only `i386` and `unix`.
- `uname -s` prints the node name, as `uname -n` does. `uname -r` prints `3.2`, `uname -m` `i386`:
  `make` looks for `3.2 i386` and `/usr/lib/libinet.a`.
- `fd_set` is in `sys/bsdtypes.h` (`x11.c`). `select()` and `gettimeofday()` are in `libinet.a`.
- The network's errno names (`ECONNREFUSED` 126, `EINPROGRESS` 101 ...) are in `net/errno.h` (`nsock.c`).
  It defines `ENAMETOOLONG` and `ENOTEMPTY` again: two cpp warnings, no harm.
- The LaserView's 64K window is at A0000 unless the X server's display string says another
  (the fifth field, `a` to `e`: A0000 to E0000). At A0000 it covers the VGA's memory, and the window
  stays on after Xlvp quits: Xvga then draws 32K too low. The VM uses `e`:
  `display LVP "1664x1200 2 14x11 e" 0 /dev/console` in `/usr/lib/X11/Xconfig`.

## Tests

- 2026-12-04, INTERACTIVE UNIX 2.2 in LEMU, WRP 4.14.5 on your computer (`127.0.0.1:8089`; `archaic 10.0.2.2:8089`):
  - Xlvp, 1664 x 1200, black and white: DuckDuckGo, Wikipedia's Interactive Systems Corporation article, clicks on links.
    ABM3 pictures.
  - Xvga `ORVGAni`, 1024 x 768, 16 colors: the same article, AB8 pictures, Page Down.
