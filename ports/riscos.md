# Archaic on MIPS RISC/os

The parts that all systems share (Colors, Pictures, Updates, Porting ...) are in [AGENTS.md](../AGENTS.md).

## Running on RISC/os

- **MIPS RISC/os 4.52** (UMIPS, MIPS Computer Systems, 1990) with RISCwindows 4.00 (X11R4 and Motif 1.1),
  on a MIPS RS2030 (R2000A) in QEMU (LEMU, `-M rs2030`).
  Kit: `riscos452rs2030-lemu` (LEMU), on osarchive in `os/risc_os/VM/`.
- Release binary: `archaic-mipsriscos`. Copy it as `/usr/local/bin/archaic`, then `chmod 755 /usr/local/bin/archaic`.
  Xlib is linked in: RISC/os has no shared libraries. Or build it there: see Building on RISC/os.
- Log in as `root` (the kit's password is `root`). RISCwindows starts with mwm and an xterm.
  In the xterm, type `archaic &`.
- **Ctrl-Q** quits.
- Archaic looks for WRP at `http://192.168.1.10:8080/`: your computer, in the kit's network (QEMU NAT:
  the kit's guest is 192.168.1.250, the host 192.168.1.10). Elsewhere: `archaic HOST:8080`, or set `WRP` to `HOST:8080`.
- The screen has 8 bits, so the pictures have the 216 web colors (see 216 colors: GIP).
- The X server blanks the screen after a while (its screen saver): move the mouse.

## Building on RISC/os

Needs the MIPS C compiler (`cc`, MIPS C 2.11) with the BSD environment (`/bsd43`), and RISCwindows
(`/usr/X11/lib/libbsdX11.a`, the headers in `/bsd43/usr/include/X11`). The kit has them.

1. Copy `Makefile` and the folder `src` to RISC/os, with rcp, ftp or NFS.
2. Build:

   ```
   make            # or: cd src; sh mkriscos
   ```

   `archaic` is about 500 KB (320 KB after strip). gcc builds it too, with the BSD environment's
   specs (`bgcc` in the kit's `/usr/local/bin`): `CC=bgcc gmake`.
3. Test: `./archaic` in an xterm.

## RISC/os: what to know

| Thing | RISC/os 4.52 kit |
|---|---|
| Computer | a MIPS RS2030 in QEMU (LEMU, `-M rs2030`): R2000A, 16 MB, and the NEC V50 I/O processor |
| Screen | 1280 x 1024, 8 bits: 256 colors (PseudoColor) |
| Window system | RISCwindows 4.00 (X11R4), `mwm` |
| Network | LANCE, BSD sockets in the BSD environment's libc. QEMU NAT |

- `SYSID` is `mipsriscos` (`RISCOS`, set by `mkriscos`). Not `riscos`: that is also Acorn's RISC OS.
- RISC/os has three environments: System V (the default), BSD 4.3 (`/bsd43`, `cc -systype bsd43`) and POSIX.
  Archaic is built in the BSD one: its libc has the sockets and the resolver, and RISCwindows has an Xlib
  for it (`libbsdX11.a`). The POSIX environment has no sockets: the kernel answers its socket calls with EINVAL.
- The BSD environment has no `stdlib.h` and no `unistd.h`: `mkriscos` passes `-DNOPROTO`, and `archaic.h`
  sets `NOUNISTD`. Its `time.h` needs `sys/types.h` first, for `time_t` (`http.c`).
- `cc` defines `mips`, `host_mips`, `MIPSEB`, `unix`, and `SYSTYPE_BSD43` in the BSD environment, but nothing
  that names RISC/os: `mkriscos` passes `-DRISCOS`.
- `uname -s` prints the node name (`riscos` in the kit). `uname -r` prints `4_52`, `uname -m` `mips`:
  `make` looks for a release like `4_52` and `mips`. `make` passes `CC=cc`: `mkriscos` adds `-systype bsd43`.

## Tests

- 2026-12-19, RISC/os 4.52 in LEMU (a copy of the kit's disk), WRP 4.14.5 on your computer (`archaic 10.0.2.2:8080`
  from a guest on QEMU's default NAT network):
  - mwm, 1280 x 1024, 216 colors: the picture test chose AB8 (42 ms). DuckDuckGo, a click on Wikipedia's MIPS
    Technologies article (61 KB in 390 ms), Page Down (59 KB in 350 ms).
  - `-t`: all 9 pictures in `test/data` (7 GIF, 2 ABM), also with `-c 256`, give the same sums as on the Mac
    (`hn2.gif`: `sum ae2b58f3`).
  - `archaic -u`: `WRP has no update: no archaic-mipsriscos in release v0.14`.
  - `make` (RISC/os make, MIPS cc) and `CC=bgcc gmake` (gcc 2.95.3, GNU make 3.80) both build it.
- 2026-12-29, Archaic 0.15 (with `page.c`) on a copy of the kit's disk, WRP 4.16.0:
  - `make` builds it with the MIPS cc. `-t`: all 15 files in `test/data`, also with `-c 256`, give the same sums as on the Mac.
  - mwm: a search, a click on Wikipedia's MIPS Technologies article. With a wrong address (`archaic 192.168.1.10:9`)
    the box "Unable to connect to WRP" comes; the address typed there connects and is kept in `/.archaic` (root's home is `/`).
- 2026-12-30: the release's 0.15 file is the code of the tag `v0.15` with this port (no `page.c`): the same picture tests,
  Wikipedia, and `archaic -u` from 0.14 to 0.15 in the kit.
- `screenshots/lemu-riscos.png`: Wikipedia's MIPS Technologies article in 216 colors, under mwm.
