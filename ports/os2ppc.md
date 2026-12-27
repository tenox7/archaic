# Archaic on OS/2 Warp for PowerPC

The parts that all systems share (Colors, Pictures, Updates, Porting ...) are in [AGENTS.md](../AGENTS.md).

## Running on OS/2 for PowerPC

- **OS/2 Warp, PowerPC Edition** (IBM, 1995/96), on the IBM 40P (PReP). In LEMU: the `40p` machine, `~/VM/OS2PPC/os2.sh`.
- OS/2 for PowerPC has no TCP/IP. Archaic has its own: SLIP on the serial port COM2 (`nslip.c`).
  On the host, `slirpbridge` (the Idris kit's SLIP bridge to libslirp) takes the other end of COM2.
  Archaic is 10.0.2.15, the host 10.0.2.2, DNS 10.0.2.3. WRP's default address is `10.0.2.2:8080`: WRP on the host.
- `os2.sh` starts the bridge (`net/slirpbridge`) and gives QEMU `-chardev pipe,id=com2,path=net/line
  -serial chardev:com2` (`net/line.in` and `net/line.out` are links to the bridge's FIFOs `to-st` and `from-st`).
- The release has it as `archaic-os2ppc.exe` (no updates: no `SYSID` yet). Its mark `@(#)Archaic for os2ppc` comes from
  `DESCRIPTION` in `archaic.def`: WRP's `/archaic-download` checks it.
- Copy `archaic.exe` to OS/2 (a CD from `media insert` with `files`: OS/2 for PowerPC reads no files from a floppy in LEMU).
  Start it in an OS/2 Window: `start archaic` or `start archaic HOST:PORT`.
- Environment variables: `SLIPCOM` (default `COM2`), `SLIPBAUD` (115200), `SLIPIP` (10.0.2.15), `SLIPDNS` (10.0.2.3).
- Ctrl-Q or the close box quits. The scroll bar is PM's own.
- `screenshots/os2ppc.png`: the 40P's S3 Trio at 1280 x 1024, Archaic with Wikipedia's OS/2 article (216n, AB8).

## Building for OS/2 for PowerPC

- The compiler: MetaWare High C R2.6h for OS/2 PowerPC (`hcoppc`, `asppc`, `ldppc`), in IBM's OS/2 PowerPC SDK
  (`sdkppc.zip`, osarchive `os/os2/PowerPC`). The tools are programs for OS/2 on Intel: they build on OS/2 Warp 4 (x86),
  not on OS/2 for PowerPC. `~/VM/OS2PPC/sdk`: a Warp 4.52 VM with the SDK in `C:\PPCSDK` (`sdkenv.cmd` sets it up).
- In `src`: `mkos2ppc.cmd` (with `HCDIR` set): each `.c` with `hcoppc -c -O`, then the link with `-Hpm -Hdef=archaic.def`.
  It makes `archaic.exe` (212 KB). `archaic.def`: `WINDOWAPI` (a PM program), 64 KB of stack.
- 3 warnings, all harmless: one in `gif.c` and one in `main.c` "possibly referenced before set" (they are set before they are used),
  one in `main.c` "'=' where '==' may have been intended" (it is meant).

## OS/2 for PowerPC: what to know

- The compiler defines `__OS2__`. `archaic.h` gives `DEFURL` 10.0.2.2:8080. No `SYSID` yet: no updates.
  `main.c` writes the picture file (`-o`) with `"wb"` (`WBIN`), as on NT.
- The display, `pm.c`: a PM window (`WinCreateStdWindow`, `FCF_VERTSCROLL`), a micro presentation space (`GPIT_MICRO`).
  PM counts y from the bottom: `pm.c` turns it over. The system font: `GpiQueryWidthTable` for the widths.
  Pictures: `GpiDrawBits` with a `BITMAPINFOHEADER2`, a row at a time, 1 or 8 bits a pixel. The target's 2 corners are both in it:
  before 0.15 it was a pixel too wide and too high, and PM stretched each picture.
- PM has one input queue for all programs: a program that does not take its messages stops all of PM. So the network
  never waits long: reads do not wait, and writes take only what fits in the driver's queue.
- The scroll bar: `SBM_SETSCROLLBAR` in 16 bits, the page's place over `sk` (at most 30000).
  While it is dragged, `WM_VSCROLL` calls `ui_poll()`, as on NT.
- `g_copy` is `WinScrollWindow`. Its clip rectangle must hold where the part is and where it goes; with only the part,
  the moved rows are cut, and a strip stays. It returns 0 when an update waits or more than the new rows must be drawn.
- Mouse: PM's button 2 is the right one, button 3 the middle.
- The network, `nslip.c`: SLIP, IP, ICMP echo, UDP for DNS, and one TCP connection (as `http.c` needs), MSS 536.
  Sequence numbers in `unsigned long` with 32-bit masks. The window is the room in the driver's receive queue
  (`ASYNC_GETINQUECOUNT`). Lost packets: sent again after 1 s, then 2, 4, 8 s.
  The serial port (`DosOpen`, `DosDevIOCtl`): 8N1, DTR and RTS on, no handshake, reads with no wait, a write timeout
  of 0.5 s. Over 65535 baud: `ASYNC_EXTSETBAUDRATE`. At open, the queues are flushed.
- **QEMU's UART and OS/2's COM driver**: the driver stops sending for good (the line status says "transmitting", with
  nothing in the queue) when the UART's "sent" interrupt comes inside the write to the THR. QEMU's does: on the 3rd
  burst after boot, at any speed. A real UART says it a bit later. LEMU's `isa-serial` has `thre-defer=on` for it
  (LEMU 0ec6c99d04: the interrupt from a bottom half); `os2.sh` sets it. Only a reboot frees a driver that has stopped.
- QEMU does not send at the baud rate: pages come at 100 to 300 KB/s.
- A program that ran from C: once can't be overwritten (Access denied) until OS/2 starts again: run a new one from
  the CD, or give it another name.

## Tests

Tested on 2026-12-09 in LEMU (40p, S3 Trio, 1280 x 1024 in 256 colors), on a copy (APFS clone) of `~/VM/OS2PPC`,
with `slirpbridge` and WRP 4.14.5 on the host:

- Without `thre-defer`: the DNS answer and the connection came, the HTTP request never went (the driver stopped).
  A test program (60 writes back to back, at 9600 and 115200) stopped on the 3rd. With `thre-defer=on`: all 60 went.
- WRP's page, the picture test (AB8, 6 ms), a search, Wikipedia's OS/2 article (216n, AB8, 51 slices), a link,
  Page Down, the arrows (`g_copy` up and down), the scroll bar's box dragged, Ctrl-Q; a wrong URL gives
  `Unable to connect to WRP`.
- Tested with 0.15 (2026-12-24), the same way: `-t`, pages, live updates (the same pixels as after a reload),
  drag, typing, the scroll bar with live updates on, Esc, Ctrl-Q.
- Not tested: a real 40P or other PReP machine, other screen depths, updates (no `SYSID`).
