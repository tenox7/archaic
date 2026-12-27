# Archaic on A/UX 1.1

The parts that all systems share (Colors, Pictures, Updates, Porting ...) are in [AGENTS.md](../AGENTS.md).
A/UX 1.1 has the same display (`mac.c`) and script (`mkaux`) as A/UX 2 and 3: read [aux3.md](aux3.md) too.
This file has what is different on A/UX 1.1.

## Running on A/UX 1.1

- A/UX 1.1 (Apple's Unix, February 1989) on a Macintosh IIx (68030), in QEMU (LEMU, `-M macii,video=lemufb`).
- Archaic is one file, `archaic`. It needs no `%archaic`.
  Install: `cp archaic /usr/toolboxbin`, then `chmod 755 /usr/toolboxbin/archaic`. That folder is on root's PATH.
- A/UX 1.1 has no Finder. Log in on the Mac's screen and type `archaic`. One Toolbox program runs at a time.
  From a telnet login it starts too: the window comes on the Mac's screen.
- Cmd-Q, Ctrl-Q, File > Quit or the close box quits. Then the console is back, with an empty screen.
- So use `--version`, `--help`, `-t` and `-u` from a telnet or serial login, or into a file:
  on the console their text is gone at once.
- Archaic looks for WRP at `http://10.0.2.2:8080/`: your computer, in QEMU's NAT.
  On another network: `archaic HOST:8080`, or set `WRP` to `HOST:8080`.
- With 256 colors, the pictures have the 216 web colors (AB8).
- `screenshots/aux1.png`: the IIx's screen, 1024 x 768 in 256 colors, with Wikipedia's A/UX article.
- The A/UX 1.1 kit (`aux11macii-lemu`) has it in `/usr/toolboxbin`.

## Building on A/UX 1.1

Needs A/UX's `cc`, `/usr/include/mac`, `/usr/lib/libmac.a`, `libat.a`, `maccrt0.o`, `low.o` and `low.ld`.
The full A/UX 1.1 install has them. It needs no `rez`.

1. Copy these 11 files into a folder on A/UX (NFS works, with a kernel from `newunix nfs`):
   `src/archaic.h`, `page.h`, `candle.h`, `main.c`, `page.c`, `html.c`, `http.c`, `gif.c`, `pic.c`, `update.c`, `nsock.c`, `mac.c` and `mkaux`.
2. `sh mkaux`: 24 s in LEMU. It makes `archaic`, 337 KB (libmac is not shared).
   `cc` warns `& before array or function: ignored` 4 times, as on A/UX 2 and 3.
3. Test, from a telnet login: `./archaic --version` says `Archaic v0.15 for aux1`.

## A/UX 1.1: what to know

- System name `aux1` (`AUX`, `AUX1`, from `mkaux`: `uname -r` says `1.1`).
- `libmac.a` has `WaitNextEvent`, but no `ui_setselect`. `mac_sel` waits as Apple's `term` does
  (`/usr/lib/mac/examples/term/term.c`): `select()` for the Toolbox's own file (`udevfd`) and the socket.
- The console draws its text on the screen itself, 1 bit a pixel, also over a Toolbox window: colored dashes.
  So `hush()` in `mac.c` sends stdout and stderr to `/dev/null` while the window is open, if they are the console.
  The window shows the errors. The kernel's own messages can still draw over it.
- `time.h` has no `time_t`: `http.c` includes `sys/types.h`.
- Tested (2026-12-24): A/UX 1.1 in LEMU, on QEMU's NAT, with WRP 4.15.0. 1024 x 768 and 640 x 480 in 256 colors.
  Pages, a search, a click on a link, live updates, Page Down, the scroll bar, the grow, zoom and close boxes,
  About, the Calculator, Paste, no WRP (the error box), `--version`, `-t`, `-u`. 0 s of CPU in 10 s with no work.
  The 8 GIF sums of `test/data` are the Mac's (`hn2.gif`: `ae2b58f3`).
  Not tested: a black and white screen, an update from a release, a real Mac.
