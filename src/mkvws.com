$! mkvws.com - build Archaic for VWS (UIS, the window system before
$! DECwindows): ARCHAIC.EXE. In the folder with the sources:
$!	@MKVWS		VAX/VMS 5 with VAX C 3.2 and UCX (1.3 or 2.0)
$!	@MKVWS CMU	MicroVMS 4.7 with VAX C 2.4 and CMU-OpenVMS/IP 6.3
$! The sources: archaic.h, page.h, candle.h, main.c, page.c, html.c, http.c,
$! gif.c, pic.c, update.c, uis.c, and nsock.c (UCX) or ncmu.c (CMU). To run it:
$!	ARCHAIC :== $dev:[dir]ARCHAIC.EXE
$!	ARCHAIC host:8080
$ ON ERROR THEN EXIT
$ NET = "NSOCK"
$ CC = "CC/NOLIST/DEFINE=(VWS=1,UCXIPC=1)"
$ LIB = "SYS$LIBRARY:UCX$IPC/LIBRARY"
$ IF P1 .NES. "CMU" THEN GOTO BUILD
$ NET = "NCMU"
$ CC = "CC/NOLIST/DEFINE=(VWS=1,CMUIP=1,NOPROTO=1,VAXC=1)"
$ LIB = ""
$BUILD:
$ CC MAIN.C
$ CC PAGE.C
$ CC HTML.C
$ CC HTTP.C
$ CC GIF.C
$ CC PIC.C
$ CC UPDATE.C
$ CC 'NET'.C
$ CC UIS.C
$ OPEN/WRITE O ARCHAIC.OPT
$ IF LIB .NES. "" THEN WRITE O LIB
$ WRITE O "SYS$SHARE:VAXCRTL/SHARE"
$ CLOSE O
$ LINK/NOMAP/EXECUTABLE=ARCHAIC MAIN,PAGE,HTML,HTTP,GIF,PIC,UPDATE,'NET',UIS,-
	ARCHAIC/OPTIONS
$ DELETE ARCHAIC.OPT;*
$ EXIT
