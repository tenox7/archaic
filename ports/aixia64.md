# Archaic on AIX 5.1 for Itanium (IA-64)

The parts that all systems share (Colors, Pictures, Updates, Porting ...) are in [AGENTS.md](../AGENTS.md).

## Running on AIX 5.1 for IA-64

- **AIX 5L 5.1** for Itanium (Project Monterey, 2001) with X11R6 and CDE, on an HP i2000 workstation
  (QEMU's `hp-i2000` in LEMU, ATI Rage 128 Pro, 1280 x 1024).
  Kit: `aix51i2000-lemu` (LEMU), on osarchive in `os/aix/Virtual/`.
  Archaic is in the kit: `/usr/local/bin/archaic`, and its source in `/usr/local/src/archaic`.
- System name `aixia64`: release binary `archaic-aixia64`. On another AIX 5.1 for IA-64 with X11, copy it as
  `/usr/local/bin/archaic`, then `chmod 755 /usr/local/bin/archaic`. Or build it there: see Building.
- Log in as `root` at the CDE login (the kit has no password). Open a terminal: type `archaic`.
- **Ctrl-Q** quits, or Close in the window's menu.
- Archaic looks for WRP at `http://10.0.2.2:8080/`: your computer, in the kit's network (QEMU NAT).
  On another network: `archaic HOST:8080`, or set `WRP` to `HOST:8080`.
  The kit has a name server (10.0.2.3), so HOST can be a name.
- The network: AIX 5.1 for IA-64 has no driver for the i2000's Intel 82559. LEMU's `-nic user,model=pcnet`
  puts IBM's 10/100 Mbps Ethernet PCI Adapter there (AIX type 23100020, an AMD Am79C971), and the kit has its driver.
- Archaic shows the pictures in the 216 web colors here (216n, see 216 colors: GIP).

## Building on AIX 5.1 for IA-64

AIX 5.1 for IA-64 has no C compiler of its own. It needs:

- gcc 3.1.1 and binutils 2.14 from the AIX5-IA64 freeware (github.com/johnsonjh/AIX5-IA64), in `/opt/freeware/bin`.
- X11's headers: the fileset `X11.adt.include`, on AIX CD 1 (`installp -acgXd /dev/cd0 X11.adt.include`).
  The X11 libraries (64-bit, `/usr/lpp/X11/lib/R6/ia64l64`) are there already.

The kit has all of these.

1. Copy these 11 files (273 KB) into a folder on AIX, with ftp, rcp, NFS or a CD:
   `src/archaic.h`, `page.h`, `candle.h`, `main.c`, `page.c`, `html.c`, `http.c`, `gif.c`, `pic.c`, `update.c`, `nsock.c`, `x11.c` and `mkaixia64`.
2. Build:

   ```
   sh mkaixia64    # compile and link with gcc: archaic, about 283 KB
   ```

   It takes about 6 minutes in the kit: gcc 3.1.1 is slow on the emulated Itanium.
   In a copy of the whole repository, `make` or `gmake` runs `mkaixia64` in `src` (`uname -m` is `ia64`).
3. Test. **Test mode, no window needed** (serve this folder from your computer: `python3 -m http.server 8077`):

   ```
   ./archaic -t http://10.0.2.2:8077/test/data/hn2.gif
   ```

   The last line ends with `sum ae2b58f3`: the same as on the other systems.

   **With the window:** `./archaic` in a CDE terminal.

## What to know

- gcc 3.1.1 for AIX/IA-64 is an early port. Its assembler (gas 2.14, run with `-x`) warns
  "Use of ... may violate WAW dependency" (or RAW) in `choice`, `pictest` and `load` (`main.c`) and `g_text` (`x11.c`).
  Each place is an if/else that gcc made into two instructions with opposite predicates (p16, p17)
  in one group: only one of them runs, and gas does not see that. Not a bug.
- `nsock.c` gets "overflow in implicit constant conversion": FIONBIO does not fit in an `int`.
  The ioctl works.
- `uname -s -r -m` says `AIX 1 ia64`. The compiler defines `_AIX`, `_AIX51` and `__ia64`.

**Measured in the kit** (QEMU on an Apple Silicon Mac):

| What | Time |
|---|---|
| decode check (`-t`, `hn2.gif`, 11 KB, 256 colors), with the download | 0.5 s |
| picture test at the start: AB8 | 0.15 s |
| Wikipedia's IBM AIX article in the window, 216 colors, after a click in a search | 7 s |
| Page Down in the article | 0.1 s |
