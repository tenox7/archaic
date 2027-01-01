# Archaic for Unix with X11 and BSD sockets (on macOS: XQuartz in /opt/X11).
# make sdl: with SDL 2 instead of X11 (macOS, Linux ...): archaic-sdl.
# make cocoa: a Cocoa window on macOS, nothing else needed: archaic-cocoa.
# make headless: no window, for tests and automation: archaic-headless.
# make sixel: in a terminal with sixel graphics (a VT340, xterm -ti vt340,
# over telnet, ssh or a serial line): archaic-sixel.
# make mac: Mac OS 6 and 7.5 on a 68k Mac, with Retro68 in
# Docker: src/build-mac/Archaic.dsk, a floppy image (see src/mkmac).
# make mint: FreeMiNT with GEM (XaAES) on the Atari, as on ARAnyM, with
# the m68k-atari-mint gcc in Docker: archaic-mint.prg (see src/mkmint).
# make tos: TOS with GEM on any ST, STE, TT or Falcon, with STinG (a
# NetUSBee or EtherNEC card), the same gcc: archaic-tos.prg (see src/mktos).
# make nt: Windows NT 3.1 and newer, for x86, MIPS, Alpha, PowerPC and ARM
# (PINT), with Microsoft's compilers in Docker (the images tenox7/ntsdk and
# tenox7/pint35sdk): archaic-ntx86.exe ... (see src/mknt).
# The old systems have a build script of their own, in src. The Idris
# (Atari ST) build is src/mk, run inside Idris; the AT&T UNIX PC (3B1)
# build is src/mkunixpc, OMRON UniOS-U's src/mkunios. On AIX 3, AIX PS/2, AIX for IA-64, HP-UX, DG/UX,
# Ultrix, SunOS, Solaris 2, A/UX, Dell UNIX, UnixWare 1, DYNIX/ptx, NCR MP-RAS, Atari System V, SCO XENIX,
# INTERACTIVE UNIX, MIPS RISC/os and Sony NEWS-OS 5, make runs the system's script (mkaix, mkaixps2,
# mkaixia64, mkhpux, mkhpux7, mkdgux, mkultrix, mksunview, mksolaris, mkaux, mkdellunix, mkriscos, mknewsos,
# mkunixware1, mkptx, mkmpras, mkasv, mkxenix: XENIX's is for MGR; make xenix11 runs
# mkxenix11, for X11, make xenixcgi mkxenixcgi, for SCO CGI; mkisc: INTERACTIVE UNIX's uname -s is the node
# name, so 3.2 on i386 with ISC's /usr/lib/libinet.a) and moves its archaic
# here (on A/UX also %archaic, its resources): their compilers do not know
# the flags below. SunOS 3 has its uname in /usr/5bin: put it on the
# PATH. CC is the compiler, also for the scripts that take one (mkaix,
# mkaixps2, mkaixia64, mkultrix, mkriscos): CC=gcc gmake (on RISC/os
# CC=bgcc, gcc with the BSD environment's specs). On NetBSD, X11 is in /usr/X11R7,
# and the program needs its run path (-R): make does both.

X11 = /opt/X11
WARN = -Wall -Wextra -Wno-unused-parameter -Wno-deprecated-non-prototype -Wno-strict-prototypes -Wno-deprecated-declarations
CFLAGS = -std=c89 -pedantic $(WARN) -O2 -I$(X11)/include
LIBS = -L$(X11)/lib -lX11

SDLCONFIG = sdl2-config

CORE = src/main.c src/page.c src/html.c src/http.c src/gif.c src/pic.c src/update.c
HDR = src/archaic.h src/page.h src/candle.h
FB = src/fb.c src/fb.h src/font6x13.h

archaic: $(CORE) src/x11.c src/nsock.c $(HDR)
	@m=; x=; case "`uname -s` `uname -r` `uname -m`" in \
	AIX*i386) m=mkaixps2 ;; \
	AIX*ia64) m=mkaixia64 ;; \
	AIX*) m=mkaix ;; \
	"HP-UX 7."*) m=mkhpux7 ;; \
	HP-UX*) m=mkhpux ;; \
	dgux*) m=mkdgux ;; \
	ULTRIX*) m=mkultrix ;; \
	SunOS?[34]*) m=mksunview ;; \
	"SunOS 5."*) m=mksolaris ;; \
	A/UX*) m=mkaux ;; \
	DYNIX/ptx*) m=mkptx ;; \
	*" 4.0 i386") m=mkdellunix ;; \
	UNIX_SV" 4.2 i386") m=mkunixware1 ;; \
	*" 4.0 mc68"*) m=mkasv ;; \
	UNIX_SV" 4.0 "*) if [ -f /etc/.relid ]; then m=mkmpras; fi ;; \
	XENIX*) m=mkxenix ;; \
	*" 3.2 i386") if [ -f /usr/lib/libinet.a ]; then m=mkisc; fi ;; \
	*" "[0-9]_[0-9]*" mips") m=mkriscos ;; \
	*" NEWS"*|NEWS-OS*) m=mknewsos ;; \
	NetBSD*) x="-I/usr/X11R7/include -L/usr/X11R7/lib -Wl,-R/usr/X11R7/lib" ;; \
	esac; \
	if [ -n "$$m" ]; then \
		echo "cd src && CC=$(CC) sh $$m && mv archaic .."; \
		cd src && CC="$(CC)" sh $$m && mv archaic .. && \
		if [ -f %archaic ]; then mv %archaic ..; fi; \
	else \
		echo "$(CC) $(CFLAGS) $$x -o $@ $(CORE) src/x11.c src/nsock.c $(LIBS)"; \
		$(CC) $(CFLAGS) $$x -o $@ $(CORE) src/x11.c src/nsock.c $(LIBS); \
	fi

# SDL 2 and Cocoa draw with fb.c, a screen in memory
archaic-sdl: $(CORE) $(FB) src/sdl.c src/nsock.c $(HDR)
	$(CC) -std=c99 $(WARN) -O2 `$(SDLCONFIG) --cflags` -c -o sdl.o src/sdl.c
	$(CC) $(CFLAGS) -o $@ $(CORE) src/fb.c src/nsock.c sdl.o `$(SDLCONFIG) --libs`
	rm -f sdl.o

archaic-cocoa: $(CORE) $(FB) src/cocoa.m src/nsock.c $(HDR)
	$(CC) $(WARN) -O2 -c -o cocoa.o src/cocoa.m
	$(CC) $(CFLAGS) -o $@ $(CORE) src/fb.c src/nsock.c cocoa.o \
		-framework Cocoa -framework QuartzCore
	rm -f cocoa.o

# no window: commands on standard input, screenshots (see src/headless.c)
archaic-headless: $(CORE) $(FB) src/headless.c src/nsock.c $(HDR)
	$(CC) $(CFLAGS) -o $@ $(CORE) src/fb.c src/headless.c src/nsock.c

# a terminal with sixel graphics: a VT340, xterm -ti vt340 ... (see src/sixel.c)
archaic-sixel: $(CORE) $(FB) src/sixel.c src/nsock.c $(HDR)
	$(CC) $(CFLAGS) -DSIXEL -o $@ $(CORE) src/fb.c src/sixel.c src/nsock.c

sdl: archaic-sdl
cocoa: archaic-cocoa
headless: archaic-headless
sixel: archaic-sixel

mac:
	sh src/mkmac

mint:
	sh src/mkmint

tos:
	sh src/mktos

nt:
	sh src/mknt

# SCO XENIX with X11 (X11R4, X386): make runs mkxenix, for MGR
xenix11:
	cd src && sh mkxenix11 && mv archaic ..

# SCO XENIX with SCO CGI (the console's screen in graphics)
xenixcgi:
	cd src && sh mkxenixcgi && mv archaic ..

# the same, with the address and undefined behaviour sanitizers
archaic-asan: $(CORE) src/x11.c src/nsock.c $(HDR)
	$(CC) $(CFLAGS) -g -O1 -fsanitize=address,undefined -o $@ $(CORE) src/x11.c src/nsock.c $(LIBS)

# K&R mode: no prototypes at all, as an old compiler would see it
knr: $(CORE) src/x11.c src/nsock.c $(HDR)
	$(CC) $(CFLAGS) -DNOPROTO -fsyntax-only $(CORE)
	$(CC) $(CFLAGS) -DNOPROTO -DREMOTE -fsyntax-only src/main.c src/page.c

test: archaic-asan archaic-headless archaic-sixel
	sh test/run.sh

clean:
	rm -rf archaic archaic-asan archaic-asan.dSYM archaic-sdl archaic-cocoa archaic-headless archaic-sixel archaic-mint.prg archaic-tos.prg archaic-nt*.exe %archaic src/build-mac

.PHONY: sdl cocoa headless sixel mac mint tos nt xenix11 xenixcgi knr test clean
