# Archaic on NCR MP-RAS

The parts that all systems share (Colors, Pictures, Updates, Porting ...) are in [AGENTS.md](../AGENTS.md).

## Running on MP-RAS

- **NCR UNIX SVR4 MP-RAS 3.02.05** (2009: UNIX System V Release 4 for Intel) with the X.Org X11R6 of the package `NCRxwin`, in QEMU (LEMU, `-M pc`: a Pentium III PC).
  Kit: `mpras30205x86-lemu`, on osarchive in `os/mpras`.
- Release binary: `archaic-mpras`. Copy it as `/usr/local/bin/archaic`, then `chmod 755 /usr/local/bin/archaic`.
  Or build it there: see Building on MP-RAS.
- In an xterm, type `archaic &`. **Ctrl-Q** quits.
- Archaic looks for WRP at `http://192.168.1.10:8080/`: your computer, in the kit's network (QEMU NAT).
  Elsewhere: `archaic HOST:8080`, or set `WRP` to `HOST:8080`.

## Building on MP-RAS

Needs NCR's High Performance C (`cc`, the package `scde`) and the X11 headers and libraries in `/usr/X11R6` (`NCRxsdk`). The kit has them.

1. Copy `Makefile` and the folder `src` to MP-RAS, with NFS, rcp or ftp.
2. Build:

   ```
   make            # or: cd src; sh mkmpras
   ```

   `archaic` is about 137 KB.
3. Test. **Test mode, no window needed** (serve this folder from your computer: `python3 -m http.server 8077`):

   ```
   ./archaic -t http://HOST:8077/test/data/hn2.gif
   ```

   The last line ends with `sum ae2b58f3`: the same as on the other systems.

   **With the window:** `./archaic` in an xterm.

## MP-RAS: what to know

Test on a copy of your MP-RAS disk, or start QEMU with `-snapshot`.

| Thing | MP-RAS kit |
|---|---|
| Computer | A PC in QEMU (LEMU, `-M pc`): Pentium III, 256 MB |
| Screen | 1024x768, 24 bits (VESA) |
| Window system | X.Org 6.8 (X11R6), Motif 1.2 with mwm, xdm |
| Network | Intel PRO/1000, BSD sockets (`libsocket`, `libnsl`). QEMU NAT: MP-RAS 192.168.1.115, **your computer 192.168.1.10** |

- `SYSID` is `mpras` (`MPRAS`, set by `mkmpras`).
- `uname -s` prints `UNIX_SV`, `uname -r` `4.0`, `uname -m` the board's name: `make` looks for `UNIX_SV 4.0` and the file `/etc/.relid`.
- `cc` is MetaWare's High C. `-Hnocopyr` leaves out its copyright lines, `-Xa` is ANSI C.
- X11R5 (package `xwin`) is in `/usr/bin/X11` and `/usr/lib`, X11R6 in `/usr/X11R6`. The build uses X11R6: the program needs `libX11.so.6.2`.
