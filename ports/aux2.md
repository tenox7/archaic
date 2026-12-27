# Archaic on A/UX 2

The parts that all systems share (Colors, Pictures, Updates, Porting ...) are in [AGENTS.md](../AGENTS.md).
A/UX 2 has the same display (`mac.c`) and script (`mkaux`) as A/UX 3: read [aux3.md](aux3.md) too.
This file has what is different on A/UX 2.

## Running on A/UX 2

- **A/UX 2.0** (Apple's Unix, with the System 6 Finder) on a Macintosh IIx (68030), in QEMU (LEMU, `-M macii`).
  Kit: `aux20macii-lemu`, on osarchive in `os/a-ux/Virtual/qemu`. It has A/UX's C compiler and the A/UX Toolbox.
  The kit has Archaic in `/usr/local/bin` since 2026-12-18. There is no release file: elsewhere, build it
  (see Building on A/UX 2).
- Archaic is two files, `archaic` and `%archaic`, as on A/UX 3. Keep them in one folder.
- Log in to the Finder as root. Apple menu > CommandShell, then type `/usr/local/bin/archaic`
  (root's sh has no `/usr/local/bin` on its PATH). A login on the modem port (the kit's telnet port 32023)
  or over the network (port 32123), as root, with root logged in to the Finder, starts it too:
  the window comes on the Finder's screen.
- **Cmd-Q** or File > Quit quits.
- Archaic looks for WRP at `http://10.0.2.2:8080/`: your computer, in the kit's network (QEMU NAT).
  On another network: `archaic HOST:8080`, or set `WRP` to `HOST:8080`.
- The kit's screen is the Two-Page Monochrome Monitor, 1152 x 870 in black and white:
  the pictures come in 2 colors (ABM). With `AUX_MONITOR=0` or `6` the kit has a color monitor, but A/UX
  starts it in black and white: Control Panel > Monitors > Colors, 256. Then the pictures have the 216 web colors (AB8).
- `screenshots/aux2.png`: the IIx's screen, 1152 x 870 in black and white, with Wikipedia's A/UX article.

**Measured in LEMU** (QEMU on an Apple Silicon Mac), with WRP on the same Mac:

| What | Time |
|---|---|
| `sh mkaux` | 8 s |
| a search page (DuckDuckGo), black and white (ABM) | 4 s from Return: WRP's time |
| Wikipedia's A/UX article, after a click on its link | 4 s |

## Building on A/UX 2

Needs the same as on A/UX 3: A/UX's `cc`, the headers in `/usr/include/mac`, `/usr/lib/libmac_s.a`,
`/usr/lib/maccrt0.o`, `low.o` and `low.ld`, and `/mac/bin/rez` and `fcnvt`. The full A/UX 2.0 install has them.

1. Copy these 12 files into a folder on A/UX:
   `src/archaic.h`, `page.h`, `candle.h`, `main.c`, `page.c`, `html.c`, `http.c`, `gif.c`, `pic.c`, `update.c`, `nsock.c`, `mac.c`, `mkaux` and `auxrsrc.r`.
   A/UX 2.0 has no NFS in its kernel (`mount -t nfs` says `unsupported file system type`). Without ftp or rcp,
   send a uuencoded tar through telnet: on your computer `nc -l 32190 < src.uu`
   (`tar --format v7 -cf src.tar FILES`, `uuencode src.tar src.tar > src.uu`), on A/UX
   `telnet 10.0.2.2 32190 > src.uu`, `/usr/ucb/uudecode src.uu`, `tar xf src.tar`.
2. **Log in to the Finder** (as any user). A/UX 2's `rez` is a Toolbox program: without a Finder login
   it stops with `Can't create low memory segment`.
3. Build, in CommandShell or a login as the same user:

   ```
   sh mkaux        # archaic, about 227 KB, and %archaic, 832 bytes
   ```

   `mkaux` sees `2.0` in `uname -r` and builds for A/UX 2 (`-DAUX2`). `cc` warns `& before array or function: ignored` 4 times, as on A/UX 3.
4. Test: `./archaic --version` says `Archaic v0.14 for aux2`. `./archaic -t` (no window) loads WRP's form and lists its parts.
   `./archaic -u` says `WRP has no update: no archaic-aux2 in release v0.14`.

## A/UX 2: what to know

Test on a copy of your A/UX disk, or start QEMU with `-snapshot`.

| Thing | A/UX 2.0 kit |
|---|---|
| Computer | Macintosh IIx in QEMU (LEMU, `-M macii`): 68030 and 68882, 32 MB |
| Screen | Apple Macintosh Display Card 8*24: the Two-Page Monochrome Monitor, 1152 x 870, black and white (`AUX_MONITOR=0`: 1152 x 870 in color, `6`: 640 x 480 in color) |
| System | A/UX 2.0: Unix (System V Release 2 with BSD parts) and the System 6 Finder (6.1.5) |
| Network | Apple's NuBus Ethernet card (`-nic ...,model=ae6`, A/UX's `ae0`), BSD sockets. QEMU NAT: A/UX 10.0.2.15, **your computer 10.0.2.2** (its 127.0.0.1), DNS 10.0.2.3, a default route |

- System name `aux2` (`AUX2`, from `mkaux`): an A/UX 3 Archaic (`aux3`) is not an update for A/UX 2.
- The A/UX 2 headers in `/usr/include/mac` include each other by their own names (`<controls.h>`),
  as Apple's `/mac/src/examples/makefile` shows (`-I/usr/include/mac`). `mkaux` gives `mac.c` that `-I`,
  and only `mac.c`: the folder also has `strings.h` and `memory.h`. `mac.c` needs no other change:
  the A/UX 2 Toolbox has the same calls (`WaitNextEvent`, `ui_setselect`, `noCD`) and the same link.
- `uname -a` says `A/UX localhos 2.0 SVR2 mc68030`; `make` at the top of the repository runs `mkaux` (`A/UX*`).
- Root's mkdir has no `-p`: `mkdir -p a/b` makes a folder named `-p`.
- Tested (2026-12-18): A/UX 2.0 in LEMU, on QEMU's NAT, with WRP 4.14.5 on the Mac's 127.0.0.1.
  Started from CommandShell, from a modem port login and from a telnet login, as root. A search, a click on a link,
  Page Down, Cmd-Q, File > Quit, a page in 216 colors on the 640 x 480 color monitor, `--version`, `--help`, `-t`, `-u`.
  `-t` with the GIFs of `test/data` (`python3 -m http.server 8077` in the repository on your computer,
  `archaic -t http://10.0.2.2:8077/test/data/hn2.gif`): the 8 sums are the Mac's (`hn2.gif`: `ae2b58f3`).
  Not tested: a double-click in the Finder, the scroll bar, the grow and zoom boxes, Edit > Paste,
  the desk accessories, a real Mac.
