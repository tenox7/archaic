# Archaic on Plan 9 (9front)

The parts that all systems share (Colors, Pictures, Updates, Porting ...) are in [AGENTS.md](../AGENTS.md).

## Running on 9front

- **9front** release 11952 (2026), the Plan 9 that is kept up to date, in QEMU (LEMU):
  - 386: `-M pc`, TCG, VESA 1024 x 768 in 16 bits, rio. The user's VM (`~/VM/Plan9/386`), not a kit yet.
  - arm64: `-M virt`, HVF. Its kernel has no screen: rio only through drawterm. The user's VM (`~/VM/Plan9`).
- Release binaries: `archaic-plan9386` (386), `archaic-plan9arm64` (arm64). With WRP on your computer:

  ```
  hget http://192.168.1.10:8080/archaic-download/archaic-plan9386 >/386/bin/archaic
  chmod 755 /386/bin/archaic
  ```

  Or build it on 9front: see Building on 9front.
- In a rio window, type `archaic`: it takes that window, as Plan 9's graphical programs do.
  Or `window archaic` for a new window. `archaic -g 800x600+40+60` sets the window's size and place
  (through `/dev/wctl`; it makes the window current, as rio wants for a resize).
  rc takes `=` as a token: give the other form with quotes, `archaic '=800x600'`.
- **Ctrl-Q** quits. rio's Delete closes the window too.
- Archaic looks for WRP at `http://192.168.1.10:8080/`: your computer on the LAN (the VMs are bridged).
  Elsewhere: `archaic HOST:8080`, or set `WRP` to `HOST:8080`. Start WRP on that address: `wrp -l 192.168.1.10:8080`.
- Updates: `SYSID` is `plan9` and the CPU (`plan9386`, `plan9amd64`, `plan9arm64`: mkfile's `-DP9$objtype`).
  APE has no `PATH`: started with no `/` in its name, Archaic updates `/$objtype/bin/archaic` (`UPDPATH`).
  Plan 9 has no `link()`: the old file goes to `archaic.old` with `rename()`, as on Windows NT.

## Building on 9front

1. Get the folder `src` to 9front. Two ways with no copy:
   - 9front's NFS client, `nfs(4)`. Your computer's `/Volumes/tmp` is pine's `/data/tmp`.
     `-u` gives the NFS user id (501 here), so that writes work:

     ```
     echo 'glenda:x:501:0::/:/bin/rc' >/tmp/passwd; echo 'wheel:x:0:glenda' >/tmp/group
     nfs -u /tmp/passwd /tmp/group -s pine 192.168.1.4
     mount -c /srv/pine /n/pine /data/tmp
     ```
   - drawterm: the computer that drawterm runs on is at `/mnt/term`.
2. Build in `src` with `mk`. To keep the objects out of the shared folder, build in a union:

   ```
   mkdir -p /usr/glenda/arc /usr/glenda/obj
   bind -c /usr/glenda/obj /usr/glenda/arc
   bind -a /n/pine/archaic/src /usr/glenda/arc
   cd /usr/glenda/arc; mk
   ```

   `archaic` is about 526 KB (386), 624 KB (arm64). `mk install` puts it in `/$objtype/bin`.
3. Test: `./archaic -t` (no window), then `archaic` in a rio window.

## 9front: what to know

| Thing | 9front 386 VM |
|---|---|
| Computer | a PC in QEMU (LEMU, `-M pc`, TCG): Pentium III, 2 GB |
| Screen | VESA (QEMU's std VGA), 1024 x 768 in 16 bits (RGB16) |
| Window system | rio, with libdraw |
| Mouse | QEMU's USB tablet: the LEMU tools put the pointer exactly where they say |
| Network | Intel 82540 (e1000), bridged to the LAN. Plan 9's own IP stack |
| Compiler | Ken Thompson's C compilers (`8c` for 386, `7c` for arm64), through APE's `pcc` |

- Archaic is built with **APE** (the ANSI/POSIX environment): `pcc`. The core needs `stdio.h`, `stdlib.h`
  and BSD sockets, which only APE has. APE also has libdraw (`draw.h`, `event.h`, `libdraw.a`):
  the display (`plan9.c`) uses it there.
- The display is `plan9.c`: fb.c's screen in memory, as Cocoa and SDL. `g_flush` loads the changed rows
  into an `XRGB32` image (the same bytes as fb's `0xRRGGBB` on a little-endian CPU) and draws them on the window.
  On a screen of 16 bits and more Archaic sees millions of colors.
- The network is `nsock.c`, on APE's sockets: `select()` is in `select.h`, and `getsockopt()` takes an `int *`
  (`-DPLAN9`). The connect waits (APE has no `FIONBIO`).
- arm64: APE's `select()` cannot end a wait. It ends one with a signal to its timer process, and the handler of a signal
  does not run there (APE's `Ureg` is not the kernel's). After 20 waits it waits until bytes come, and the window is dead.
  So `n_read()` only looks with `select()`, and sleeps 2 ms between two looks (`P9NAP`).
- APE's `draw.h` and `event.h` have their own `Image` and `Event`: `plan9.c` renames them (`DImage`, `DEvent`)
  before it includes `archaic.h`. `draw.h` needs `_PLAN9_SOURCE`.
- `pcc` warns `function args not checked` for each K&R function: no harm.
- Plan 9 has no `-D` of its own for the system: `mkfile` gives `-DPLAN9`.
- Keys: Return comes as `\n`, and `Kdown` is `0x80` (`Kview`). The wheel is buttons 4 and 5 (bits 8 and 16).
- rio keeps the window's pixels: an uncovered window needs no expose. After a move or resize, libdraw calls
  `eresized()`: a new size gives `E_SIZE`, else the window is drawn again from the image.
- The window's title goes to `/dev/label`.
- Automation in the 386 VM: a shell on the serial port, started once in a rio window:
  `rc -i </dev/eia0 >/dev/eia0 >[2=1] &`. Then send lines that end in `\n` (not `\r`) with the serial tools.
  A window that `window` makes from there gets rio's namespace, not this shell's binds.
- arm64: the same `mk` builds it (`archaic: arm64 plan 9 executable`). The 386 system has no arm64 APE libraries,
  so build on arm64 itself (drawterm `-G -c` runs the commands).

## Tests

- 2026-12-06, 9front 11952 386 in LEMU, WRP 4.14.3 on your computer (`192.168.1.10:8080`), 1024 x 768 x 16:
  - WRP's start page, DuckDuckGo, Wikipedia's Plan 9 from Bell Labs article: AB8 pictures in 216 colors, links.
  - The C menu: 2p (ABM pictures, black and white), back to 216n.
  - Typing in the address box, Return, the wheel, Page Up and Page Down, a drag of Archaic's scroll bar.
  - rio's Resize: WRP makes the page again at the new size. `-g 700x500+40+60`: the window's size and place.
    Ctrl-Q quits.
  - Updates: a build marked 0.13, `./archaic -u`: `Archaic upgraded to 0.14`, from release v0.14 through WRP,
    `archaic.old` kept. `hget` of `/archaic-download/archaic-plan9386`: the release's file (same MD5).
  - Files to the Mac: 9front's NFS client times out on `cp` of a large file (8 KB writes over UDP).
    `dd -bs 1024` works.
- 2026-12-06, 9front 11952 arm64 in LEMU (HVF): it builds, and `archaic -t` reads WRP's start page.
  The window was not tested (no drawterm window).
- 2026-12-24, 0.15 on both CPUs, with NAT; arm64's window through 9front's `vncs`: live updates (in 216 colors and in 2,
  the same pixels as after a reload), drag, typing, scrolling, `-u`, Ctrl-Q.
