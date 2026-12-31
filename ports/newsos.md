# Archaic on Sony NEWS-OS

The parts that all systems share (Colors, Pictures, Updates, Porting ...) are in [AGENTS.md](../AGENTS.md).

## Running on NEWS-OS

- **NEWS-OS 3.2 to 6.1.2** on Sony's NEWS workstations, 68k and MIPS, in QEMU (LEMU). Each kit is on osarchive in `os/newsos/virtual/`:

| NEWS-OS | Machine | Release binary | Kit |
|---|---|---|---|
| 3.2 | PWS-1560 (68030) | `archaic-newsosm68k` | `newsos32-pws1560-lemu` |
| 3.3 | NWS-1580 (68030) | `archaic-newsosm68k` | `newsos33-nws1580-lemu` |
| 4.1C | NWS-1250 (68030) | `archaic-newsosm68k` | `newsos41c-nws1250-lemu` |
| 4.1R | NWS-3260 (R3000) | `archaic-newsos4mips` | `newsos41r-nws3260-lemu` |
| 4.2.1R | NWS-5000X (R4400) | `archaic-newsos4mips` | `newsos421-nws5000x-lemu` |
| 5.0.1U | NWS-3260 (R3000) | `archaic-newsos501mips` | `newsos501-nws3260-lemu` |
| 5.0.2U | NWS-3260 (R3000) | `archaic-newsos5mips` | `newsos502-nws3260-lemu` |
| 6.1.2 | NWS-4000 (R4600) | `archaic-newsos5mips` | `newsos612-nws4000-lemu` |

- Copy the binary as `/usr/local/bin/archaic`, then `chmod 755 /usr/local/bin/archaic`. Or build it there: see Building on NEWS-OS.
- Log in as `root` (the kits have no password) and start X11: `xinit` on 3.2, `startx` on 3.3, 4.1 and 5.0.1U.
  4.2.1R, 5.0.2U and 6.1.2 have a login window. In a terminal, type `archaic &`.
- **Ctrl-Q** quits.
- Archaic looks for WRP at `http://192.168.1.10:8080/`: your computer, in the kits' network (QEMU NAT).
  Elsewhere: `archaic HOST:8080`, or set `WRP` to `HOST:8080`.
- The NWS-1250 and the NWS-3260 have a black and white screen. The others have 8 bits, so the pictures have the 216 web colors (see 216 colors: GIP).

## Building on NEWS-OS

Needs Sony's C compiler and X11. All kits but 6.1.2 have both: build for 6.1.2 on 5.0.2U.

1. Copy `Makefile` and the folder `src` to NEWS-OS, with rcp, ftp or NFS.
2. Build:

   ```
   cd src; sh mknewsos     # NEWS-OS 5: make does it too
   ```

3. Test: `./archaic` in a terminal.

The 68k release binary is built on 3.2 (it runs on 3.3 and 4.1C too), `newsos4mips` on 4.1R, `newsos5mips` on 5.0.2U.
Build in `/usr/tmp`, not in `/tmp`: that is a memory disk of 2 MB on 3.2, and the compiler needs room there.

## NEWS-OS: what to know

- NEWS-OS 3 and 4 are a 4.3BSD. NEWS-OS 5 and 6 are System V Release 4: `cc` is in `/usr/ccs/bin`, and the sockets are in `libsocket` and `libnsl`.
- `cc` defines `sony`, and on MIPS `mips`. `SYSID` comes from these and from `SYSTYPE_SYSV`; `mknewsos` passes no name.
- The 68k `cc` is a K&R compiler: `mknewsos` finds it (it does not know the word `mips`) and passes `-DNOPROTO`.
- NEWS-OS 3 has no `stdlib.h` and no `unistd.h` (`NOUNISTD`). `time.h` of 3 and 4 needs `sys/types.h` first (`http.c`).
- NEWS-OS 3 and 4 have no `uname`, and their `make` stops at a missing command: so use `sh mknewsos` there.
- 5.0.1U runs only ECOFF programs, not the ELF programs of 5.0.2U and 6.1, so it has its own binary. Its `cc` 2.0 does not define `_SYSTYPE_SYSV`: `archaic.h` knows it by that.
- 5.0.1U empties `/usr/tmp` at the boot. Start its X server from the console, not with rsh: started with rsh, it stood still after a while, and all programs and network logins ended with it (seen 3 times; the cause is not known).

## Tests

- 2026-12-31, Archaic 0.15 (with `page.c`) on copies of the kits' disks, in LEMU, with WRP on the host:
  - On all 8 releases: `-t` with the 8 GIF files in `test/data`, also with `-c 256`, gives the same sums as on the Mac (`hn2.gif`: `sum ae2b58f3`).
    The 7 ABM files were not run with `-t`: the web server gave them no ABM type. ABM and AB8 were checked by eye, in the pages.
  - On all 8 releases: the window, an address typed in it, Wikipedia. A click in the page: 4.2.1R and 6.1.2. Scrolling and Ctrl-Q: 4.1R.
  - Build with `sh mknewsos`: 3.2, 3.3, 4.1R, 5.0.1U and 5.0.2U. With `make`: 5.0.1U and 5.0.2U.
- `screenshots/lemu-newsos.png`: Wikipedia's Sony NEWS article in 216 colors on NEWS-OS 6.1.2, with Sony's desktop.
