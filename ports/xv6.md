# Archaic on xv6

The parts that all systems share (Colors, Pictures, Updates, Porting ...) are in [AGENTS.md](../AGENTS.md).

## Running on xv6

- **xv6 for RISC-V**, MIT's teaching Unix, in QEMU (LEMU), with the kernel of LEMU's kit `xv6-riscv64-lemu` (on osarchive in `os/xv6/Virtual/`). Archaic is on its disk.
- MIT's own xv6 has no network and no screen. The kit's kernel is [xv6-riscv-net](https://github.com/pandax381/xv6-riscv-net) (TCP/IP: microps) with a patch for a screen, a keyboard and a mouse: LEMU, `machines/riscv-virt/xv6/xv6-riscv-lemu.patch`.
- Type `archaic`. It takes the whole screen, 1024 x 768 in true color. **Ctrl-Q** quits, and the shell is back.
- Archaic looks for WRP at `http://10.0.2.2:8080/`: port 8080 of your computer, in QEMU's NAT.
  Elsewhere: `archaic HOST:8080`. HOST is a number: xv6 has no DNS.
- Keys: as on other systems. The arrows, Page Up, Page Down, Home, End and the wheel scroll. The keyboard is a US one.

xv6 for x86-64 (`xv6-x86_64-lemu`) has no network: no Archaic there.

## Building

On another computer, with a riscv64 gcc. xv6 has no compiler.

1. Get xv6-riscv-net, apply LEMU's patch and build it: see `machines/riscv-virt/README.md` in LEMU.
2. In `src`:

   ```
   sh mkxv6 XV6DIR
   ```

   `TOOLPREFIX` is the compiler's prefix (default `riscv64-linux-gnu-`).
3. In XV6DIR: `make fs.img`. It takes `user/_archaic` along.

## xv6: what to know

- The display is `src/xv6.c`: `fb.c`'s screen in memory, and one system call, `gfx()`: take the screen, copy pixels to it, read events. The kernel has no window and no pointer: `xv6.c` draws the pointer.
- The network is `src/nxv6.c`: `socket`, `connect`, `send`, `recv`, at most 2048 bytes a call. There is no `select()`: the system call `waitio()` waits for the socket, a key or the mouse.
- `connect()` waits: a refused connection ends at once, one with no answer after 12 seconds.
- There is no C library with `sprintf` or `FILE`: `src/xv6lib.c` and the headers in `src/xv6/` have what Archaic uses. The guard of its `stdio.h` is not `_STDIO_H`: xv6's `kernel/types.h` leaves out its types when it sees that name.
- The stack of a program is one page (4 KB): too small. `xv6lib.c` starts Archaic on a stack of its own, 64 KB.
- A file has at most 268 KB. Archaic has 89 KB, stripped.
- The clock is the CPU's `time` counter, 10 MHz in QEMU. The kernel must allow it (`scounteren`).
- No environment: no `$WRP`. The address typed in the window is kept in `/archaic.wrp`.
- No updates (no `SYSID`): a new Archaic comes with a new disk.

## Tests

- 2027-01-01, Archaic 0.15 on xv6 in LEMU (3 CPUs), with WRP 4.16.0 on the host: an address typed in the window, Wikipedia in 216 colors, a click in the page, scrolling with the keys and the wheel, live updates, a server that refuses, Ctrl-Q. Pictures come at 2 MB/s.
- Not tested: real hardware.
- `screenshots/lemu-xv6.png`: Wikipedia's xv6 article.
