# Archaic on OPENSTEP

The parts that all systems share (Colors, Pictures, Updates, Porting ...) are in [AGENTS.md](../AGENTS.md).

## Running on OPENSTEP 4.2

- **OPENSTEP 4.2** for Intel (Patch 4), on real hardware: an ITX-Llama (Vortex86EX, 500 MHz,
  128 MB), a Voodoo3 at 1280 x 1024 in 32 bits. Not a kit: the user's machine.
- No release binary yet: build it on OPENSTEP (see Building on OPENSTEP). It makes `archaic`
  and `Archaic.app`, the same program in an app wrapper, with the candle as its icon.
- Start `Archaic.app` from the Workspace (a double-click, or from the dock), or `archaic` in a
  Terminal. `archaic -g 900x700` sets the window's size, `=900x700+40+60` its place too.
- WRP's address: `archaic HOST:8080`, else `$WRP`, else the user's defaults, which the apps
  that the Workspace starts get too:

  ```
  defaults write Archaic WRP 192.168.1.10:8080
  ```

  OPENSTEP 4.2's `defaults` is the one for `NSUserDefaults`; NeXTSTEP 3's `dwrite` writes
  another database, which Archaic does not read. With none of these: `127.0.0.1:8080`.
- **Command-Q** (the Alt key on a PC keyboard), Quit in the menu, or the window's close button quit.
- Updates: no `SYSID` yet, so no updates (a build that the release does not have).

## Building on OPENSTEP

1. Get the folder `src` to OPENSTEP: FTP, or NFS.
2. In `src`: `sh mkopenstep`. It compiles each file with OPENSTEP's `cc` (gcc 2.7.2.1 with
   NeXT's Objective-C), and links with `-framework AppKit -framework Foundation`.
   `archaic` is about 150 KB. `Archaic.app` is a folder with the same program and `Archaic.tiff`.
3. Test: `./archaic -t` (no window), then `open Archaic.app`, or a double-click in the Workspace.

`sh mkopenstep -DDEFURL='"http://192.168.1.10:8080/"'` builds in another default for WRP.

## OPENSTEP: what to know

| Thing | ITX-Llama |
|---|---|
| Computer | Vortex86EX (a 486-class SoC) at 500 MHz, 128 MB |
| Screen | 3dfx Voodoo3, 1280 x 1024 in 32 bits (a DriverKit driver of its own; VESA works too) |
| Window system | Display PostScript (the window server), with OPENSTEP's AppKit |
| Network | RDC R6040 (a DriverKit driver of its own), OPENSTEP's BSD sockets |
| Compiler | NeXT's cc: gcc 2.7.2.1, ANSI C and Objective-C |

- The display is `openstep.m`: fb.c's screen in memory, as Cocoa and SDL. `g_flush` turns the
  changed rows into 3 bytes a pixel and draws them with `NSDrawBitmap`, the AppKit's way to
  Display PostScript's `image`. The view is not flipped: its y goes up, so the rows are turned
  around in `drawfb` and in the clicks. `drawRect:` draws from fb too, for an expose.
- Archaic draws its own scroll bar (`g_bar` 1). An `NSScroller` would be the system's own.
- The colors: `g_colors` asks the window's depth limit (else the default one): on a screen of
  24 or 32 bits, millions. WRP's C menu then stays at 216n; 256d gives the pictures' own colors.
- The network is `nsock.c`, as it is.
- The Workspace starts an app with arguments of its own: `-MachLaunch PORT N`, and `-NX...`
  and `-NS...` with a value. `openstep.m` has `main()`: it takes them away, and calls
  Archaic's `main()`, which `mkopenstep` compiles as `archaic_main` (`-Dmain=archaic_main`).
  Archaic would stop at them with its usage line.
- The Workspace starts only a program with an `__ICON` segment: `mkopenstep` puts in
  `archaic.iconheader` (its `__header`) and `archaic.tiff` (`app`), as Project Builder's
  `app.make` does. Without it the Workspace says `Cannot exec ...: (not a valid program)`
  in `/tmp/console.log`.
- `archaic.tiff` is the candle of `archaic.ico` (32 x 32, 16 colors) at 48 x 48, the size of
  NeXT's icons: each pixel 1.5 times, with no smoothing; the alpha is premultiplied, as NeXT's
  TIFFs are.
- OPENSTEP's libc has no `putenv`: `openstep.m` puts `WRP=` into a new `environ` itself.
- `[[NSDPSContext currentContext] flush]` sends the drawing to the window server
  (`DPSFlush` is not in the libraries).
- The menu is NeXT's: a column at the top left, with Info, Hide and Quit.
- Keys: `NSEvent`'s characters, and its function keys for Page Up, Page Down and the arrows.
  The right button is button 3; so is Control and the left button.
- `/tmp/console.log` gets what an app started from the Workspace writes to stderr.

## Tests

- 2026-12-21, OPENSTEP 4.2 (Patch 4) on the ITX-Llama, 1280 x 1024 x 32,
  WRP on another computer on the LAN:
  - `archaic -t`: WRP's start page, its form and items.
  - `Archaic.app` from the Workspace: watson.ch and others in 216 colors (AB8 pictures,
    "21 KB in under 1 ms"), apple.com and bbc.com, links, Archaic's scroll bar, the menu.
    The screenshot (`screenshots/openstep.png`) is from OPENSTEP's Grab.app.
  - A page that never ends loading in WRP's Chromium (apple.com once) holds up WRP's next
    requests too: WRP's problem, not Archaic's. Restarting WRP helps.
  - WRP's address from `defaults write Archaic WRP ...`, with the app's own name.
