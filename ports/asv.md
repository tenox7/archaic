# Archaic on Atari System V (ASV)

The parts that all systems share (Colors, Pictures, Updates, Porting ...) are in [AGENTS.md](../AGENTS.md).

## Running on ASV

- **Atari System V 1.1-06** (UNIX System V Release 4.0 for the Atari TT030, 1992) with X11R4 and mwm,
  in Hatari (tenox7/hatari, branch main) with its Riebl card (VME, `la` driver) and NAT.
  The disk `asv-ultimate.img.lz` (osarchive `os/asv/diskimages`) has Archaic in `/usr/local/bin/archaic` since 2026-11-30.
- Release binary: `archaic-asv`. Copy it as `/usr/local/bin/archaic`, then `chmod 755 /usr/local/bin/archaic`.
  Or build it there: see Building on ASV.
- Log in at xdm as `root` (no password: Return at Password). mwm wants a click in a window before keys go to it.
  In an xterm, type `archaic &`.
- **Ctrl-Q** quits.
- Archaic looks for WRP at `http://10.0.2.2:8080/`: your computer, in Hatari's NAT (with `--nat-loopback on`).
  Elsewhere: `archaic HOST:8080`, or set `WRP` to `HOST:8080`.
- The TT's screen in high resolution is 1280 x 960 with 1 bit (mono): the pictures are ABM, dithered to black and white.
  The picture test chose ABM (148 ms, ABM3 5.2 s).
- `screenshots/hatari-asv.png`: the TT's screen, Archaic at 1240 x 920 (`archaic =1240x920+16+16`), Wikipedia's Atari TT030 article
  (WRP 4.14.5 in Docker on the Mac).

## Building on ASV

Needs gcc and X11R4's headers and libraries (the Devel tape's `dvl` class). The asv-ultimate disk has gcc 3.3.6
(`/usr/bin/cc` is gcc 3.3.6) and GNU make (`gmake`).

1. Copy `Makefile` and the folder `src` to ASV, with ftp, rcp or NFS.
   NFS works through Hatari's NAT: `mount -F nfs HOST:/dir /mnt`.
2. Build:

   ```
   gmake           # or: cd src; sh mkasv
   ```

   `make` sees `4.0` and `mc68030` in `uname`: it runs `src/mkasv`. `archaic` is about 125 KB.
3. Test: `./archaic --version` says `Archaic v0.14 for asv`. `./archaic -t -n` prints WRP's page.
   **With the window:** `./archaic` in an xterm.

## ASV: what to know

| Thing | ASV in Hatari |
|---|---|
| Computer | Atari TT030: 68030 with MMU, 68882, 10 MB ST-RAM, 64 MB TT-RAM |
| Screen | TT high resolution, 1280 x 960 mono |
| Window system | X11R4 (`/usr/include/X11`, `/usr/lib/libX11.so`), Motif 1.1 mwm, xdm |
| Network | Riebl card (Am7990), BSD sockets (`libsocket`, `libnsl`). Hatari's NAT: ASV 10.0.2.15, **your computer 10.0.2.2** |

- `SYSID` is `asv` (`ASV`, set by `mkasv`). gcc 3.3.6 defines `__m68k__`, `__svr4__` and `__motorola__`.
- `uname -s` is `UNIX_System_V`, `-r` `4.0`, `-m` `mc68030`.
- The Hatari mouse tools can't see the X pointer (no Line-A under X): move with dx and dy, then `pointer-locate`.
