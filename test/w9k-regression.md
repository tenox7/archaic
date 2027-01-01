# Windows/9000 regression checklist

Build on local HP-UX 7 storage using the native compiler: `sh mkhpux7`.
Check both `--version` results. Start the Windows/9000 build with WMDIR
pointing at the active manager and the same WRP endpoint as the baseline.

* Compare desktop colors before launch, during browsing and after exit.
* Test native scrollbar arrows and elevator, keyboard page scrolling.
* Resize repeatedly, minimize/restore, move and cover/uncover the window.
* Drag and release buttons, change focus during a drag, check input recovery.
* Check wide/tall windows, negative geometry offsets and small sizes.
* Compare idle CPU use and response to typing and clicking.
* Repeat with multiple windows; close using the manager and browser controls.
* Build X11 and run portable framebuffer tests to check shared code.

Use a copy of the system disk. Keep the original working binary and upstream reference separate.
