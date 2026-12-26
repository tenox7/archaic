# Archaic on Sequent DYNIX/ptx

The parts that all systems share (Colors, Pictures, Updates, Porting ...) are in [AGENTS.md](../AGENTS.md).

## Running on DYNIX/ptx

- **DYNIX/ptx V4.1.3** (Sequent, 1995: UNIX System V Release 4 for Intel) with X11R5 and Motif (ptx/WINDOWS), in QEMU (LEMU, `-M sequent-els`: an EISA 486).
  Kit: `dynixptx413x86-lemu`, on osarchive in `os/dynix`.
- Release binary: `archaic-ptx4`. Copy it as `/usr/local/bin/archaic`, then `chmod 755 /usr/local/bin/archaic`.
  Or build it there: see Building on DYNIX/ptx.
- PTX has X programs, but no X server: Archaic opens on an X server on the network, such as Xephyr or XQuartz on your computer.
  Log in at xdm (mwm), as the kit's README says. In an xterm, type `archaic &`.
- **Ctrl-Q** quits.
- Archaic looks for WRP at `http://10.0.2.2:8080/`: your computer, in the kit's network (QEMU NAT).
  Elsewhere (a bridged VM): `archaic HOST:8080`, or set `WRP` to `HOST:8080`.
- The X server decides the colors: with 256 or more, the pictures have the 216 web colors (AB8).

## Building on DYNIX/ptx

Needs Sequent's C compiler (`/bin/cc`, V4.1.3) and the X11 headers and libraries of ptx/WINDOWS (on the default paths). The kit has both.

1. Copy `Makefile` and the folder `src` to PTX, with rcp or ftp.
2. Build:

   ```
   make            # or: cd src; sh mkptx
   ```

   `archaic` is about 155 KB.
3. Test. **Test mode, no window needed** (serve this folder from your computer: `python3 -m http.server 8077`):

   ```
   ./archaic -t http://HOST:8077/test/data/hn2.gif
   ```

   The last line ends with `sum ae2b58f3`: the same as on the other systems.

   **With the window:** `./archaic` in an xterm.

## DYNIX/ptx: what to know

Test on a copy of your PTX disk, or start QEMU with `-snapshot`.

| Thing | DYNIX/ptx kit |
|---|---|
| Computer | Sequent's EISA machine in QEMU (LEMU, `-M sequent-els`): i486, 64 MB |
| Screen | none for X: an X server on the network (xdm, XDMCP) |
| Window system | X11R5, mwm, xdm |
| Network | WD8013, BSD sockets (`libsocket`, `libnsl`). QEMU NAT: PTX 10.0.2.15, **your computer 10.0.2.2** |

- `SYSID` is `ptx4` (`PTX4`, set by `mkptx`).
- `cc -Xa` is ANSI C. Its default, `-Xt`, keeps K&R's unsigned promotions. It says `portability warning` about `long long` in `sys/types.h`: ignore that.
- `fd_set` is in `sys/select.h`, not in `sys/time.h`.
- `uname -s` prints `DYNIX/ptx`, `uname -r` `4.0`: `make` looks for `DYNIX/ptx`.
- `cc` that crashes now and then (`core dumped`) is QEMU's fault, not the source's: a store of an 80-bit number over a page boundary went to the wrong page (`target/i386/tcg/access.c`, found with this port). Start `make` again, or use a LEMU with the fix.
