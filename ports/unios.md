# Archaic on OMRON UniOS-U

The parts that all systems share (Colors, Pictures, Updates, Porting ...) are in [AGENTS.md](../AGENTS.md).

## Running on UniOS-U

- **UniOS-U 1.40** on the OMRON LUNA-68K (68030, 1280 x 1024, 256 colors), in QEMU (LEMU). The kit is on osarchive in `os/unios/virt/`: `luna68k-unios140-lemu`.
- Copy the binary as `/usr/local/bin/archaic`, then `chmod 755 /usr/local/bin/archaic`. Or build it there: see Building on UniOS-U.
- Log in as `root` and start X11:

  ```
  /usr/bin/X11/xinit /usr/bin/X11/kterm -- /usr/bin/X11/Xsx :0 >& /dev/null
  ```

  In the terminal window, type `archaic &`. `archaic =1180x900+50+70 &` gives the size and the place.
- **Ctrl-Q** quits.
- Archaic looks for WRP at `http://200.10.10.1:8080/`: your computer, in the kit's network (QEMU NAT).
  Elsewhere: `archaic HOST:8080`, or set `WRP` to `HOST:8080`.

### The window manager takes the clicks

`uwm`, as OMRON sets it up, takes every click in a window for itself: no program gets one. Put this into `.uwmrc` in the home directory (for root: `/.uwmrc`), then start `/usr/bin/X11/uwm &`:

```
resetbindings
f.menu =	:	root	:right down	:" X11R3 - OMRON"
f.move =	ctrl:	w|i	:middle down
f.raise =	ctrl:	w|i	:left down
```

Now a click goes to the program, and Ctrl with a button to `uwm`.

## Building on UniOS-U

1. Copy the folder `src` to UniOS, with rcp, ftp or NFS.
2. Build, 12 seconds:

   ```
   cd src; sh mkunios
   ```

3. Test: `./archaic` in a terminal.

## UniOS-U: what to know

- It is UNIX System V Release 2 with BSD sockets and NFS. Its `uname` gives the node name, so `make` does not find the system: use `sh mkunios`.
- `cc` is a K&R compiler (`-DNOPROTO`). There is no `stdlib.h` and no `fd_set`: `select()` takes int masks.
- X11 is Release 3. Color pictures have a bug: the server wants as many bytes as if each line were filled up to 32 bytes, but draws lines that are filled up to 4. With a width of 32, 64, 96 ... both are the same.
  So `g_pix` makes each picture that wide, and a clip hides the rest. Xlib also says 64 bits a pixel where there are 8 (`PIX8`).
- There is no DNS: only names in `/etc/hosts`. WRP needs none.

## Tests

- 2027-01-01, Archaic 0.15 on UniOS-U 1.40 in LEMU, with WRP on the host:
  - `-t` with the 8 GIF files in `test/data`, also with `-c 256`, gives the same sums as on the Mac (`hn2.gif`: `sum ae2b58f3`). The ABM and AB8 files were not run with `-t`: the web server gave them no type. AB8 was checked by eye, in the pages.
  - The window, an address typed in it, Wikipedia, a click on a link, the scroll bar, typing in Wikipedia's search box with live updates, Ctrl-Q.
- Not tested: a LUNA with a screen of 1 or 4 planes, real hardware.
- `screenshots/lemu-unios.png`: Wikipedia's LUNA article in 216 colors, with `uwm`.
