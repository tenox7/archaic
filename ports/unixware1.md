# Archaic on UnixWare 1.0

The parts that all systems share (Colors, Pictures, Updates, Porting ...) are in [AGENTS.md](../AGENTS.md).

## Running on UnixWare 1.0

- **UnixWare 1.0 Personal Edition** (Univel, 1992: UNIX System V Release 4.2 for Intel PCs) with X11, in QEMU (LEMU, `-M pc-i440fx`).
  The user's VM, not a kit yet.
- Release binary: `archaic-unixware1`. Copy it as `/usr/local/bin/archaic`, then `chmod 755 /usr/local/bin/archaic`.
  Or build it there: see Building on UnixWare 1.0.
- Log in on the desktop as `root` (or a desktop user). In a Terminal (Accessories), type `archaic &`.
- **Ctrl-Q** quits.
- Archaic looks for WRP at `http://192.168.1.10:8080/`: your computer, on the LAN and in the VM's NAT
  (`runs.sh`: QEMU NAT with the host at 192.168.1.10). Elsewhere: `archaic HOST:8080`, or set `WRP` to `HOST:8080`.
- The VM's screen is 1280 x 1024 in 256 colors: the pictures have the 216 web colors (AB8).

## Building on UnixWare 1.0

UnixWare 1.0 Personal Edition has no C compiler and no X11 headers. The VM has:

- `cc`: the USL C Compilation System 3.0 from UnixWare 2.01 (`/usr/ccs/bin/cc`), made to run on 1.0
  (see the VM's README). UnixWare 1's own SDK should do as well; not tried.
- X11 headers in `/usr/X/include/X11`: from the UnixWare 2.0 SDK, package `dtxtdev` (compressed files: `gzip -d` them).
  The X11 libraries are 1.0's own, in `/usr/X/lib`.

1. Copy `Makefile` and the folder `src` to UnixWare, with NFS, ftp or rcp.
2. Build:

   ```
   make            # or: cd src; sh mkunixware1
   ```

   `archaic` is about 137 KB.
3. Test: `./archaic` in a Terminal on the desktop.

## UnixWare 1.0: what to know

| Thing | UnixWare 1.0 VM |
|---|---|
| Computer | a PC in QEMU (LEMU, `-M pc-i440fx`): Pentium, 32 MB |
| Screen | QEMU's VGA (Bochs VBE), 1280 x 1024 in 256 colors, with a driver made from the ET4000 one |
| Window system | X11 in `/usr/X`, the UnixWare Desktop (OPEN LOOK) |
| Network | WD8003E, BSD sockets (`libsocket`, `libnsl`). LAN: UnixWare 192.168.1.112, your computer 192.168.1.10 |

- `SYSID` is `unixware1` (`UNIXWARE1`, set by `mkunixware1`).
- `cc -Xa` is ANSI C. It defines only `i386` and `unix`.
- `mkunixware1` compiles `nsock.c` with no `-O`: the optimizer makes wrong code for the loop in `n_open()` that clears `sa`.
  It also cleared the end of `update.c`'s CRC table, so before 0.15 no update was installed (`came broken`).
- `uname -s` prints `UNIX_SV`, `uname -r` `4.2`: `make` looks for `UNIX_SV 4.2` on `i386`.
- 1.0's `libc.so.1` has some functions only as `_abi_NAME` (`gettimeofday`, `syslog`, `select` ...).
  1.0's own link-time `libc.so` has a stub `NAME` for each; 2.01's has none, and the link stops with
  `syslog` (from `libsocket`) and `gettimeofday` undefined. The VM's `/usr/ccs/lib/libc.so` has the stubs
  (`abistubs.sh` in the VM's folder).
- Telnet does not take root: log in as a user, then `su -`.
