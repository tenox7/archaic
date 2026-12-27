$! mkvms.com - build Archaic on VMS 5.5 (VAX) with DEC C, for DECwindows
$! (X11) and UCX TCP/IP: ARCHAIC.EXE. In the folder with the sources:
$!	@MKVMS
$! The sources: archaic.h, page.h, candle.h, main.c, page.c, html.c, http.c,
$! gif.c, pic.c, update.c, nsock.c, x11.c. To run it:
$!	ARCHAIC :== $dev:[dir]ARCHAIC.EXE
$!	ARCHAIC host:8080
$ ON ERROR THEN EXIT
$ DEFINE/NOLOG X11 DECW$INCLUDE		! <X11/Xlib.h> is DECW$INCLUDE:XLIB.H
$! the names with their types: X11 alone is the logical name
$ CC = "CC/DECC/PREFIX=ALL/NOLIST"
$ CC MAIN.C
$ CC PAGE.C
$ CC HTML.C
$ CC HTTP.C
$ CC GIF.C
$ CC PIC.C
$ CC UPDATE.C
$ CC NSOCK.C
$ CC/WARNINGS=DISABLE=IMPLICITFUNC X11.C	! XUI's Xlib.h declares no functions
$ LINK/NOMAP/EXECUTABLE=ARCHAIC MAIN.OBJ,PAGE.OBJ,HTML.OBJ,HTTP.OBJ,GIF.OBJ,PIC.OBJ,-
	UPDATE.OBJ,NSOCK.OBJ,X11.OBJ,SYS$INPUT/OPTIONS
SYS$SHARE:DECW$XLIBSHR/SHARE
$ DEASSIGN X11
$ EXIT
