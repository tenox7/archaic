# Archaic on Solaris 2

The parts that all systems share (Colors, Pictures, Updates, Porting ...) are in [AGENTS.md](../AGENTS.md).

## Running on Solaris

- **Solaris 2.5.1 for PowerPC** (Sun, 1996: SunOS 5.5.1, UNIX System V Release 4) with OpenWindows, in QEMU (LEMU, `-M 40p`: an IBM Power Series 6015).
  Kit: `sol251powerpc-lemu`, on osarchive in `os/sunos/Virtual/qemu/powerpc`. Archaic is in it: Programs > Archaic Web Browser.
- Release binary: `archaic-solaris251ppc`. Copy it as `/usr/local/bin/archaic`, then `chmod 755 /usr/local/bin/archaic`.
  Or build it there: see Building on Solaris.
- In a Shell Tool, type `archaic &`. `archaic =1180x810+50+150 &` gives the size and the place.
- **Ctrl-Q** quits.
- Archaic looks for WRP at `http://10.0.2.2:8080/`: your computer, in the kit's network (QEMU NAT).
  Elsewhere: `archaic HOST:8080`, or set `WRP` to `HOST:8080`.

## Building on Solaris

Needs gcc, or Sun's WorkShop C (`cc`), and the X11 headers (`SUNWxwinc`). The kit has them.

1. Copy `Makefile` and the folder `src` to Solaris, with NFS, rcp or ftp.
2. Build, half a minute:

   ```
   CC=gcc make     # or: cd src; sh mksolaris
   ```

   `archaic` is about 150 KB.
3. Test. **Test mode, no window needed** (serve this folder from your computer: `python3 -m http.server 8077`):

   ```
   ./archaic -t http://HOST:8077/test/data/hn2.gif
   ```

   The last line ends with `sum ae2b58f3`: the same as on the other systems.

   **With the window:** `./archaic` in a Shell Tool.

## Solaris: what to know

Test on a copy of your Solaris disk, or start QEMU with `-snapshot`.

| Thing | Solaris 2.5.1 PowerPC kit |
|---|---|
| Computer | An IBM 40P in QEMU (LEMU, `-M 40p`): PowerPC 604, 128 MB |
| Screen | 1280x1024, 256 colors (Weitek P9100) |
| Window system | OpenWindows 3.5.1 with olwm, xdm |
| Network | AMD PCnet, BSD sockets (`libsocket`, `libnsl`). QEMU NAT: Solaris 10.0.2.15, **your computer 10.0.2.2** |

- `SYSID` is `solaris251ppc` (`SOLARIS2`, set by `mksolaris`, and `__ppc`, set by the compiler). On SPARC and Intel, `mksolaris` is not tested, and a build has no `SYSID`: no updates.
- This Solaris runs little-endian, unlike the other PowerPC Unix systems.
- `uname -s` prints `SunOS`, `uname -r` `5.5.1`: `make` takes SunOS 5 for Solaris, 3 and 4 for SunView.
- `FIONBIO` is in `sys/filio.h`, not in `sys/ioctl.h`.
- `netinet/in.h` brings in `sys/param.h`, which has a `SYSNAME` of its own: `nsock.c` drops Archaic's.
- olwm gives the keyboard only to a window that asks for it (the input hint, `XSetWMHints`). Without it, a click put the cursor into the address field, but the keys went to the window that had them before.
