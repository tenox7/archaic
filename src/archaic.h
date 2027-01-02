/* archaic.h - Archaic, a very small web browser for old systems.
 *
 * It is a client of WRP, the Web Rendering Proxy
 * (github.com/tenox7/wrp): WRP runs a modern browser on a modern
 * machine and sends the page as a GIF picture with a click map. Archaic
 * shows WRP's form (text fields, buttons, menus), the GIF, and sends the
 * clicks back.
 *
 * The code is meant to build with very old C compilers too:
 * - K&R style function definitions; prototypes only through P(), so
 *   -DNOPROTO turns them off for a pre-ANSI compiler
 * - no const, enum, void *, struct assignment or structs passed by value
 * - parameters only int, long or pointers (no char, short or float)
 * - no arrays in local (auto) variables: Whitesmiths C on Idris gets
 *   a[n - 1] wrong for them. Make them static.
 * - plain char may be signed or unsigned: use unsigned char for bytes
 * - int may be 16 bits: use long for byte counts and pixel offsets
 * - no sprintf precision of 1023 or more (%.1500s): DEC C on VMS prints
 *   nothing and returns -1. Copy long strings with scopy()
 * - only a few library calls: malloc, free, sprintf, printf, fprintf,
 *   getenv, time (and fopen, getc, putc, fwrite, fclose, fflush for the
 *   file with WRP's address and the -t and -o test options). No string.h: the core has its own small helpers.
 *
 * One port = one display file (g_ functions) and one network file
 * (n_ functions) next to the portable core (main.c, page.c, html.c,
 * http.c, gif.c, pic.c). See AGENTS.md. The displays for modern systems (SDL, Cocoa)
 * may use newer C.
 */
#ifndef ARCHAIC_H
#define ARCHAIC_H

#include <stdio.h>

#ifdef NOPROTO
#define P(a) ()
#else
#define P(a) a
#endif

/* The version. The program carries it as "@(#)Archaic 0.10" (what(1)
 * shows it): WRP reads it in the files of the release, for the updates
 * (update.c). VERSION is the number alone. */
#ifndef IDENT
#define IDENT "@(#)Archaic 0.15"
#endif
extern char ident[];
#define VERSION (ident + 12)
/* VAX C (mkvws.com; VAXC=1 for VAX C 2.4) gives main's 0 to VMS as it
 * is: an empty warning (%NONAME-W-NOMSG). Its main is in uis.c: 0 there
 * is success */
#ifdef VAXC
#define main archaic
#endif

/* WRP's address when none is given: WRP's default port. In the emulators
 * the host is 10.0.2.2 (slirp, QEMU's user network): Whitesmiths C
 * (_WSLAS) means Idris, gcc's unixpc the AT&T UNIX PC (3B1), SUNVIEW
 * (mksunview's build) SunOS 3 or 4 with SunView, __hpux HP-UX,
 * __DGUX__ DG/UX, _AIX AIX and __MINT__ FreeMiNT (ARAnyM's slirp), also
 * TOS (ATARITOS, mktos's build: Hatari's NetUSBee NAT) (WRP
 * does not run there), _WIN32 Windows NT (QEMU's NAT) and __NetBSD__
 * with __m68k__ NetBSD on the Atari TT (Hatari's NetUSBee NAT), ASV
 * (mkasv's build) Atari System V on the TT (Hatari's Riebl NAT). AUX
 * (mkaux's build) is A/UX: in the A/UX 3 kit, QEMU's NAT has the host at
 * 192.168.1.10 (A/UX 1 and 2, AUX1 and AUX2: at 10.0.2.2), as in the Dell UNIX kit (DELLUNIX, mkdellunix's build)
 * and on UnixWare 1.0 (UNIXWARE1, mkunixware1's build), and for SCO
 * XENIX (M_XENIX, MGR: mgr.c, or X11: XENIX11) on the LAN, as in its VM,
 * INTERACTIVE UNIX (ISC, mkisc's build), MIPS RISC/os (RISCOS, mkriscos's
 * build: the RISC/os kit's NAT) and Plan 9 (PLAN9, mkfile's build).
 * PTX4 (mkptx's build) is Sequent DYNIX/ptx, in its kit: QEMU's NAT,
 * 10.0.2.2. MPRAS (mkmpras's build) is NCR MP-RAS: 192.168.1.10, in its
 * kit and on the LAN. SOLARIS2 (mksolaris's build) is Solaris 2, in its
 * kit: QEMU's NAT, 10.0.2.2. sony (Sony's cc) is NEWS-OS: 192.168.1.10, in its
 * kits (QEMU's NAT) and on the LAN. UNIOS (mkunios's build) is OMRON
 * UniOS-U: 200.10.10.1, in its kit (QEMU's NAT; td1 in its /etc/hosts).
 * VWS (mkvws.com's build) is VMS with VWS in SIMH: SIMH's NAT
 * (UCX on VMS 5, CMUIP: CMU-OpenVMS/IP on VMS 4). */
#ifndef DEFURL
#ifdef VWS
#define DEFURL "http://10.0.2.2:8080/"
#endif
#ifdef _WSLAS
#define DEFURL "http://10.0.2.2:8080/"
#endif
#ifdef unixpc
#define DEFURL "http://10.0.2.2:8080/"
#endif
#ifdef u3b2
#define DEFURL "http://10.0.2.2:8080/"
#endif
#ifdef SUNVIEW
#define DEFURL "http://10.0.2.2:8080/"
#endif
#ifdef __hpux
#define DEFURL "http://10.0.2.2:8080/"
#endif
#ifdef __DGUX__
#define DEFURL "http://10.0.2.2:8080/"
#endif
#ifdef _AIX
#define DEFURL "http://10.0.2.2:8080/"
#endif
#ifdef __MINT__
#define DEFURL "http://10.0.2.2:8080/"
#endif
#ifdef _WIN32
#define DEFURL "http://10.0.2.2:8080/"
#endif
#ifdef __OS2__		/* OS/2 PPC: slirpbridge on COM2 (nslip.c) */
#define DEFURL "http://10.0.2.2:8080/"
#endif
#if defined(__NetBSD__) && defined(__m68k__)
#define DEFURL "http://10.0.2.2:8080/"
#endif
#ifdef ASV
#define DEFURL "http://10.0.2.2:8080/"
#endif
#ifdef AUX
#if defined(AUX1) || defined(AUX2)
#define DEFURL "http://10.0.2.2:8080/"
#else
#define DEFURL "http://192.168.1.10:8080/"
#endif
#endif
#ifdef DELLUNIX
#define DEFURL "http://192.168.1.10:8080/"
#endif
#ifdef UNIXWARE1
#define DEFURL "http://192.168.1.10:8080/"
#endif
#ifdef PTX4
#define DEFURL "http://10.0.2.2:8080/"
#endif
#ifdef MPRAS
#define DEFURL "http://192.168.1.10:8080/"
#endif
#ifdef SOLARIS2
#define DEFURL "http://10.0.2.2:8080/"
#endif
#ifdef sony
#define DEFURL "http://192.168.1.10:8080/"
#endif
#ifdef UNIOS			/* UniOS-U in its LEMU kit: QEMU's NAT (mkunios) */
#define DEFURL "http://200.10.10.1:8080/"
#endif
#ifdef M_XENIX
#define DEFURL "http://192.168.1.10:8080/"
#endif
#ifdef ISC
#define DEFURL "http://192.168.1.10:8080/"
#endif
#ifdef RISCOS
#define DEFURL "http://192.168.1.10:8080/"
#endif
#ifdef PLAN9			/* 9front in LEMU, on the LAN (mkfile's build) */
#define DEFURL "http://192.168.1.10:8080/"
#endif
#ifdef VMS			/* VMS in SIMH or LEMU, on the LAN (mkvms.com) */
#ifndef VWS
#define DEFURL "http://192.168.1.10:8080/"
#endif
#endif
#ifdef QNX2			/* QNX 2.21 in LEMU (mkqnx2) */
#define DEFURL "http://10.0.2.2:8080/"
#endif
#ifdef QNX4			/* QNX 4.25 in LEMU (mkqnx4) */
#define DEFURL "http://10.0.2.2:8080/"
#endif
#ifdef QNX6			/* QNX 6.0 to 6.5 in LEMU (mkqnx6) */
#define DEFURL "http://10.0.2.2:8080/"
#endif
#ifdef MINIXST			/* Minix 2.0 on the Atari ST in Hatari (mkminixst) */
#define DEFURL "http://10.0.2.2:8080/"
#endif
#ifdef XV6			/* xv6 for RISC-V in LEMU (mkxv6) */
#define DEFURL "http://10.0.2.2:8080/"
#endif
#ifndef DEFURL
#define DEFURL "http://127.0.0.1:8080/"
#endif
#endif

#define WRPPORT ":8080"		/* WRP's port in them: for a host typed alone */

/* WRPFILE: the file that keeps WRP's address when the user typed it in
 * the window (main.c's keepwrp): $WRP and an address in the options go
 * before it. It is in the folder that the variable WRPHOME names, or with
 * WRPPROG next to the program, else its name says where. */
#ifdef VMS
#define WRPFILE "SYS$LOGIN:ARCHAIC.WRP"
#endif
#ifdef macintosh		/* next to Archaic Options (mac.c) */
#define WRPFILE "Archaic Address"
#endif
#ifdef ATARITOS			/* next to ARCHAIC.INF (tos.c) */
#define WRPFILE "ARCHAIC.WRP"
#define WRPPROG
#endif
#if defined(_WIN32) || defined(__OS2__)
#define WRPFILE "archaic.wrp"
#define WRPPROG
#endif
#ifdef QNX2
#define WRPFILE "/config/archaic.wrp"
#endif
#ifdef XV6			/* no environment */
#define WRPFILE "/archaic.wrp"
#endif
#ifdef PLAN9			/* its variable is home */
#define WRPFILE "lib/archaic"
#define WRPHOME "home"
#endif
#ifndef WRPFILE
#define WRPFILE ".archaic"
#define WRPHOME "HOME"
#endif

/* The system, for the updates (update.c): Archaic's file for it in the
 * GitHub release is archaic-NAME, and the program carries "@(#)Archaic
 * for NAME", which WRP checks. A build with no SYSID gets no updates:
 * macOS, Linux, a new port (cc -DSYSID='"@(#)Archaic for NAME"' gives
 * one). UPDPATH: where the program is put, if Archaic can't find its
 * file by its name and the search path. NORENAME: the system has no
 * rename(); NOUNISTD: no unistd.h (update.c includes it only for an
 * ANSI compiler, as the 3B1's gcc). SIXEL (sixel.c, in a terminal): no
 * SYSID from the system, whose file in the release is the build for its
 * window system; -DSYSID gives one. */
#ifndef SYSID
#ifndef SIXEL
#ifdef _WSLAS
#define SYSID "@(#)Archaic for idris"
#define UPDPATH "/usr/X/bin/archaic"
#define NORENAME
#define NOUNISTD
#endif
#ifdef unixpc
#define SYSID "@(#)Archaic for 3b1"
#define NORENAME
#define NOUNISTD
#endif
#ifdef u3b2
#define SYSID "@(#)Archaic for 3b2"
#define NORENAME
#define NOUNISTD
#endif
#ifdef SUNVIEW
#ifdef sparc
#define SYSID "@(#)Archaic for sun4"
#endif
#ifdef mc68020
#define SYSID "@(#)Archaic for sun3"
#endif
#endif
#ifdef __hpux
#ifdef HPUX7			/* mkhpux7: X11, and Windows/9000 (W9K) */
#ifdef W9K
#define SYSID "@(#)Archaic for hpux7m68kw9k"
#else
#define SYSID "@(#)Archaic for hpux7m68k"
#endif
#else
#ifdef __hp9000s300
#define SYSID "@(#)Archaic for hpux9m68k"
#else
#define SYSID "@(#)Archaic for hpux9"
#endif
#endif
#endif
#ifdef __DGUX__
#define SYSID "@(#)Archaic for dgux"
#endif
#ifdef _AIX
#ifdef _IBMR2
#define SYSID "@(#)Archaic for aix3"
#endif
#ifdef ps2
#define SYSID "@(#)Archaic for aixps2"
#endif
#ifdef __ia64
#define SYSID "@(#)Archaic for aixia64"
#endif
#endif
#ifdef ultrix
#define SYSID "@(#)Archaic for ultrix4"
#endif
#ifdef ATARITOS
#define SYSID "@(#)Archaic for tos"
#else
#ifdef __MINT__
#define SYSID "@(#)Archaic for mint"
#endif
#endif
#ifdef AUX
#ifdef AUX1
#define SYSID "@(#)Archaic for aux1"
#else
#ifdef AUX2
#define SYSID "@(#)Archaic for aux2"
#else
#define SYSID "@(#)Archaic for aux3"
#endif
#endif
#endif
#ifdef DELLUNIX
#define SYSID "@(#)Archaic for dellunix"
#endif
#ifdef UNIXWARE1
#define SYSID "@(#)Archaic for unixware1"
#endif
#ifdef PTX4
#define SYSID "@(#)Archaic for ptx4"
#endif
#ifdef MPRAS
#define SYSID "@(#)Archaic for mpras"
#endif
/* Solaris 2 (mksolaris): a system for each CPU. PowerPC had only 2.5.1 */
#ifdef SOLARIS2
#ifdef __ppc
#define SYSID "@(#)Archaic for solaris251ppc"
#endif
#endif
#ifdef QNX4
#define SYSID "@(#)Archaic for qnx4"
#endif
/* QNX 6 (mkqnx6): one program for 6.0 (libph.so.1), one for 6.1 to 6.5
 * (built on 6.1: libph.so.2, which the later ones have too) */
#ifdef QNX6
#ifdef QNX60
#define SYSID "@(#)Archaic for qnx60"
#else
#define SYSID "@(#)Archaic for qnx6"
#endif
#endif
#ifdef ASV
#define SYSID "@(#)Archaic for asv"
#endif
#ifdef MINIXST
#define SYSID "@(#)Archaic for minixst"
#endif
/* INTERACTIVE UNIX: its rename() (libinet.a) does not replace a file
 * that is there (EEXIST): the new file goes in as with no rename() */
#ifdef ISC
#define SYSID "@(#)Archaic for isc"
#define NORENAME
#endif
#ifdef RISCOS
#define SYSID "@(#)Archaic for mipsriscos"
#define NOUNISTD	/* the BSD environment: no unistd.h, no stdlib.h */
#endif
/* Sony NEWS-OS (mknewsos): one program for the 68k machines (3 and 4, a
 * 4.3BSD), one for MIPS with NEWS-OS 4 (a 4.3BSD), one for MIPS with
 * NEWS-OS 5 and 6 (System V Release 4) */
#ifdef sony
#ifndef mips
#define SYSID "@(#)Archaic for newsosm68k"
#define NOUNISTD	/* NEWS-OS 3 has no unistd.h, no stdlib.h */
#else
#ifdef SYSTYPE_SYSV
#ifdef _SYSTYPE_SYSV
#define SYSID "@(#)Archaic for newsos5mips"
#else	/* 5.0.1: it has an older cc, and runs ECOFF programs, not ELF */
#define SYSID "@(#)Archaic for newsos501mips"
#endif
#else
#define SYSID "@(#)Archaic for newsos4mips"
#endif
#endif
#endif
/* OMRON UniOS-U on the LUNA-68K (mkunios): System V Release 2 with BSD
 * sockets */
#ifdef UNIOS
#define SYSID "@(#)Archaic for uniosm68k"
#define NOUNISTD
#endif
/* Plan 9 (9front, mkfile's build with APE): a system for each CPU, from
 * mkfile's -DP9$objtype. APE has no PATH: UPDPATH is the CPU's bin */
#ifdef PLAN9
#ifdef P9386
#define SYSID "@(#)Archaic for plan9386"
#define UPDPATH "/386/bin/archaic"
#endif
#ifdef P9amd64
#define SYSID "@(#)Archaic for plan9amd64"
#define UPDPATH "/amd64/bin/archaic"
#endif
#ifdef P9arm64
#define SYSID "@(#)Archaic for plan9arm64"
#define UPDPATH "/arm64/bin/archaic"
#endif
#endif
/* VMS on the VAX (DEC C, mkvms.com): the program is dev:[dir]archaic.exe,
 * a new one is its next version (update.c) */
#ifdef VMS
#ifdef vax
#ifdef VWS
#ifdef CMUIP
#define SYSID "@(#)Archaic for vmsvaxvwscmu"	/* mkvws.com CMU: VMS 4 */
#else
#define SYSID "@(#)Archaic for vmsvaxvws"	/* mkvws.com: VWS (UIS) */
#endif
#else
#define SYSID "@(#)Archaic for vmsvax"
#endif
#endif
#ifdef __ia64
#define SYSID "@(#)Archaic for vmsia64"
#endif
#endif
#ifdef M_XENIX
#ifdef XENIX11
#define SYSID "@(#)Archaic for xenix386x11"	/* mkxenix11: X11 */
#else
#ifdef XENIXCGI
#define SYSID "@(#)Archaic for xenix386cgi"	/* mkxenixcgi: SCO CGI */
#else
#define SYSID "@(#)Archaic for xenix386"	/* mkxenix: MGR */
#endif
#endif
#define NORENAME
#endif
/* NetBSD on any 68k machine (Atari, Amiga, Mac, HP 300, Sun-3 ...):
 * one ELF program for all; built on NetBSD 6.1.4 */
#if defined(__NetBSD__) && defined(__m68k__)
#define SYSID "@(#)Archaic for netbsdm68k"
#endif
/* Windows NT (ntwin.c, nwin.c): a system for each CPU */
#ifdef _WIN32
#ifdef _M_IX86
#define SYSID "@(#)Archaic for ntx86"
#endif
#ifdef _M_MRX000
#define SYSID "@(#)Archaic for ntmips"
#endif
#ifdef _M_ALPHA
#define SYSID "@(#)Archaic for ntalpha"
#endif
#ifdef _M_PPC
#define SYSID "@(#)Archaic for ntppc"
#endif
#ifdef _M_ARM
#define SYSID "@(#)Archaic for ntarm"
#endif
#endif
#endif /* SIXEL */
#ifndef UPDPATH
#define UPDPATH "/usr/local/bin/archaic"
#endif
#endif
#ifdef SYSID
extern char sysid[];		/* update.c: SYSID, */
#define SYSNAME (sysid + 16)	/*  and the name after "@(#)Archaic for " */
#endif

/* BIGTAB: a table that is too big for a machine whose named data must fit in
 * 64 KB. C86 Plus on QNX 2 (a 286 program) puts a far array in a segment of
 * its own; one that other files see too, only if it has a value (BIGTAB0).
 * Elsewhere they are nothing. */
#ifdef QNX2
#define BIGTAB far
#define BIGTAB0 = { 0 }
#else
#define BIGTAB
#define BIGTAB0
#endif

/* p - q, two places in one block of memory: on a 16-bit machine an int is
 * too small for it in a block of more than 32 KB */
#ifdef QNX2
#define PDIFF(p, q) ((long)(unsigned)((p) - (q)))
#else
#define PDIFF(p, q) ((long)((p) - (q)))
#endif

/* SLICEMAX: a slice of the tall picture has at most this many bytes (then
 * the frame shows more of them, and Archaic keeps more: NSLICE). Under
 * 64 KB by some rows (pic.c's omark) */
#ifdef QNX2
#define SLICEMAX 56000L
#define NSLICE 64
#endif

/* a line end from the network. Not '\n': on QNX 2 that is 036, the line
 * end of its files. In a string: "\r\012" */
#define LF 012

/* LIVE: live updates. WRP tells Archaic what changed on the page, and
 * Archaic draws only that (main.c's livework). Not for the DMD 5620
 * (REMOTE): its slices are in the terminal. */
#ifndef REMOTE
#define LIVE 1
#endif

/* DRAG: a drag on WRP's picture goes to the page, as a hand's: a map
 * moves with it (main.c's mousereq). It needs the live updates, which
 * show what the page then does, and a display that tells when a button
 * goes up (E_UP): unixpc.c does not. Not tried yet on QNX 2, where one
 * file has 64 KB of code at most: main.c had no room before page.c. */
#ifdef LIVE
#ifndef unixpc
#ifndef QNX2
#define DRAG 1
#endif
#endif
#endif

/* limits: all memory is static or comes from malloc once per image */
#define MAXITEM 600		/* words, fields, buttons, images on a page */
#define MAXOPT 120		/* <OPTION>s on a page */
#define MAXFORM 4		/* <FORM>s on a page */
#define MAXIMG 8		/* <IMG>s on a page */
#define POOLSZ 12000		/* text of a page */
#define MAXVAL 300		/* longest text field value */
#define MAXURL 1600		/* longest URL or form data */
#define MAXPAGE 30000		/* longest HTML page (bytes) */
#define MAXTITLE 80
#define MAXW 2048		/* widest image */

/* page items */
#define I_TEXT 1		/* a word */
#define I_BR 2			/* line break */
#define I_PARA 3		/* paragraph break */
#define I_FIELD 4		/* <INPUT TYPE=TEXT> or PASSWORD */
#define I_BUTTON 5		/* <INPUT TYPE=SUBMIT> */
#define I_HIDDEN 6		/* <INPUT TYPE=HIDDEN> */
#define I_SELECT 7		/* <SELECT> */
#define I_IMAGE 8		/* <IMG> */

typedef struct item {
	int type;
	int x, y, w, h;		/* where the layout put it */
	int sp;			/* white space before it */
	int form;		/* its <FORM>, or -1 */
	char *href;		/* the link it is in, or 0 */
	char *name;		/* field, button, select: NAME */
	char *text;		/* word, button label, image SRC */
	char *val;		/* field: value (MAXVAL bytes) */
	int size;		/* field: SIZE in characters */
	int pass;		/* field: TYPE=PASSWORD */
	int opt, nopt, sel;	/* select: first option, count, selected */
	int img;		/* image: index in imgs[], or -1 */
	int iw;			/* image: WIDTH */
	long ih;		/* image: HEIGHT. A page can have 100000 rows */
	int ismap;		/* image: ISMAP */
} Item;

typedef struct opt {
	char *val;
	char *text;
	int dis;		/* DISABLED */
} Opt;

typedef struct form {
	char *action;
	int post;		/* METHOD=POST */
} Form;

typedef struct image {
	int w, h;		/* 0 until the GIF header has come */
	int bpl;		/* bytes in a row */
	int depth;		/* the pixels: 1 or 8 bits (set before pic_load) */
	unsigned char *bits;	/* rows of pixels. 1 bit: 1 = black, high bit
				 * left. 8 bits: a color number each */
	unsigned char *pal;	/* 8 bits: 256 colors, 3 bytes each (red,
				 * green, blue 0 to 255); 1 bit: 0 */
	int kind;		/* what it came as: P_GIF, P_ABM ... (pic_load) */
} Image;

/* html.c: the page */
extern Item BIGTAB items[];
extern int nitems;
extern Opt opts[];
extern int nopts;
extern Form forms[];
extern int nforms;
extern char title[];
int html_parse P((char *buf, int len));

/* http.c: URLs and HTTP/1.0 */
extern char http_url[];		/* where the answer came from, after redirects */
extern char http_type[];	/* Content-Type */
extern char http_err[];		/* why http_open failed */
extern long http_len;		/* Content-Length, -1 if none */
extern long http_got;		/* body bytes read so far */
extern int http_status;
extern char http_host[];	/* the server of the last http_open() */
extern int http_port;
extern int http_noconn;		/* 1: http_open could not connect (http_err: why) */
extern char *http_accept;	/* the request's Accept: what Archaic takes */
extern char *http_note;		/* a note for WRP's log, for the next request */
extern long http_fast;		/* X-Fast-Length: the body's size in the type
				 * that decodes fastest, when the server
				 * chose among more than one; else 0 */
#ifdef LIVE
extern long http_ver;		/* X-Wrp-Ver: the version of the page's picture
				 * that the body's rows are of (main.c: live
				 * updates); 0 if the server names none */
long http_wire P((void));	/* the bytes the last http_open()'s request took
				 * on the line so far, both ways, with headers */
long http_num P((int n));	/* a number of n bytes from the body, or -1 */
/* the live updates' bytes on the line, for the status line: */
void http_madd P((long n));	/*  n more, */
long http_rate P((void));	/*  bytes a second now, -1 with no clock, */
void http_rtext P((char *t, long r));	/*  and that as text */
#endif
int http_open P((char *url, char *post));
int http_getc P((void));
/* the body's bytes with no call for each: see http.c */
extern unsigned char *http_p, *http_e;
int http_more P((void));
void http_sync P((void));
#define HGETC() (http_p < http_e ? *http_p++ : http_more())
void http_close P((void));
void http_pump P((void));	/* take what the network has, without waiting */
long now P((void));		/* seconds */
long nowms P((long *res));	/* a clock in ms, off by *res at most */
/* the two kinds of pictures, as main.c times them (see its choice()) */
typedef struct choice {
	int small;		/* Archaic asks for 1: the small kind, 0: the fast one */
	long t[2];		/* ms its pictures took, asked for as [0] fast, [1] small, */
	long r[2];		/*  their bytes in the fast type, */
	int n[2];		/*  and how many they were */
	int trial;		/* 1: the kind asked for is tried, the other is in use */
	int left;		/* pictures until the next trial */
	int gap;		/* how many that was the last time */
} Choice;
int lesstime P((Choice *c, int a, int b, int pct, int sure, long res));
void mstext P((long ms, char *s));	/* a time for the status line */
long lscale P((long v, long a, long b));	/* v * a / b */
void url_join P((char *base, char *ref, char *out));
void url_enc P((char *out, char *s));
int lc P((int c));
int strieq P((char *a, char *b));
int strnieq P((char *a, char *b, int n));
void scopy P((char *d, char *s, int max));

/* pic.c: a picture from the body. A GIF: the pixels as im->depth says
 * (set it before). WRP's ABM: 1 bit. 0 ok, -1 not a picture or broken */
int pic_load P((Image *im));
#define P_GIF 1			/* Image's kind: a GIF, */
#define P_ABM 2			/*  WRP's ABM, */
#define P_AB3 3			/*  ABM packed for a slow line (ABM3), */
#define P_AB8 4			/*  WRP's AB8 (colors); 0: not a picture */
void pic_rows P((Image *im, int y, int n));	/* http_sync(), then img_rows() */
void pic_fill P((unsigned char *p, long n, int c));	/* n bytes to c */
#define pic_wipe(p, n) pic_fill(p, n, 0)		/* n bytes to 0 */
/* n bytes from s to d, the first one first (d after s: they may overlap) */
void pic_copy P((unsigned char *d, unsigned char *s, long n));
#ifdef LIVE
/* The packed rows of a rectangle of w x h pixels from the body into buf:
 * ABM's tokens for depth 1 (rows of whole bytes), AB8's for depth 8. For
 * the live updates (main.c). 0 ok, -1 a broken one, or the body ended */
int pic_rect P((unsigned char *buf, int w, int h, int depth));
#endif
unsigned long pic_sum P((Image *im));	/* the pixels' and colors' sum */
int pic_save P((Image *im, char *name));	/* write a PBM or PPM: 0, or -1 */
/* gif.c: a GIF, after its first 2 bytes "GI" */
int gif_load P((Image *im));

/* main.c and page.c: called from the other files */
extern int stop;		/* set to end the load that is running */
int ui_poll P((void));		/* handle events while the network waits */
void img_rows P((Image *im, int y, int n));	/* rows y.. y+n-1 are new */
void say P((char *s));		/* status line */
void ui_note P((int phase));	/* http.c: what http_open() does now, */
#define H_CONNECT 1		/*  connecting to http_host, */
#define H_WAIT 2		/*  waiting for the answer, */
#define H_BODY 3		/*  the headers have come; 0: no load */
#ifdef LIVE
int ui_idle P((void));		/* headless.c: 1 while Archaic only waits for a
				 * change of the page (a live update) */
#endif
void ui_what P((char *s));	/* update.c: what comes ("": show nothing), */
void ui_prog P((void));		/*  and how much of it has come */

/* update.c: ask WRP for the newest Archaic, install it if it can */
int upd_run P((char *wrp, char *prog));
extern char upd_msg[];		/* what it did, or why not */
#define U_NONE 0		/* this is the newest */
#define U_ERR 1			/* no answer, or WRP has no file for this system */
#define U_OUT 2			/* a newer one is out: Archaic can't install it */
#define U_DONE 3		/* installed, for the next start */
#define U_FAIL 4		/* the install failed */
#define U_STOP 5		/* stopped */

/* events from the display */
#define E_NONE 0
#define E_KEY 1			/* key: character in key */
#define E_DOWN 2		/* mouse button key (1 left 2 middle 3 right) at x, y */
#define E_EXPOSE 3		/* draw x, y, w, h again */
#define E_SIZE 4		/* the window is now w x h */
#define E_QUIT 5		/* the window was closed */
#define E_SCROLL 6		/* scroll y units of key, down if y > 0: */
#define S_PIXEL 0		/*  pixels (a trackpad) */
#define S_STEP 1		/*  a quarter of the window (the wheel, the arrows) */
#define S_PAGE 2		/*  a window less 2 lines (Page Up, Page Down) */
#define S_TO 3			/*  to place y of the page (0 up to g_sbar's max) */
#define E_UP 7			/* mouse button key let go at x, y */
#define E_MOVE 8		/* the mouse moved to x, y with a button down */

typedef struct event {
	int type;
	int x, y, w, h;
	int key;
} Event;

/* the display: one of x10.c, x11.c, unixpc.c, sunview.c, sdl.c, cocoa.m ...
 * Colors: 0 white, 1 black. x, y are the top left corner, also for
 * text. sdl.c and cocoa.m draw with fb.c (a screen in memory). g_fd:
 * the display's file, for the network's select(); -1 if it has none.
 * g_colors: how many colors the display shows, 2 if only black and
 * white (1L << 24 for true color). A display with more than 2 draws the
 * pictures' colors with g_pix: rows of 8-bit color numbers, and pal,
 * the red, green and blue (0 to 255) of each of the 256. Archaic calls
 * g_pix only if g_colors is more than 2.
 * g_ms: a clock in milliseconds, from any start (for the spinner); -1
 * if the system has none: the spinner then steps each time the network
 * waits (n_read).
 * g_event: wait 0 = don't wait, 1 = wait for an event, 2 = wait at most
 * about 1/10 s (the repeat of Archaic's scroll bar); a display that
 * can't wait for a time waits as for 1.
 * g_copy: move the part x, y, w, h of the window dy rows down (up if
 * dy < 0), for a scroll: Archaic then draws only the rows that come in.
 * 0 if it did not (a part of the window was covered, or the display
 * can't): Archaic then draws all of it again.
 *
 * The scroll bar: a system that has scroll bars (Cocoa, SunView, Win32,
 * the 3B1's window frame) uses its own, and sets g_bar to 0. Archaic then calls
 * g_sbar when the page moves: the page is at place pos, 0 up to max, and
 * vis pixels of it show. The display sends E_SCROLL for its scroll bar.
 * A system with none (SDL, X11 with no toolkit, X10) sets g_bar to 1:
 * Archaic draws its own at the right of the window, in the style of the
 * Atari ST's GEM, and uses E_UP and E_MOVE to drag it. */
/* REMOTE (dmd.c, a terminal on a slow line): the display keeps the
 * slices of the page's picture itself. g_slice passes the body that
 * comes on to it, for its slot s (the slice at page row y0), and fills
 * im's size and kind: 0 when the display has all of it, -1 if it was
 * stopped or came short, -2 if the display can't take this picture type,
 * -3 if it has no memory for it. g_view: the
 * frame is at x, y, w x h and its top row is page row oy: the display
 * draws its rows a up to b - 1 again. g_drop: slot s is free. g_spin:
 * the display turns the spinner at x, y itself (on), or takes it away.
 * g_gauge: for the next g_slice, the display shows how much of it has
 * come in a bar at x, y, w x h. g_hole: the display shows no rows of a
 * slice that comes at x, y, w x h (an open list is there); w 0: none. */
#ifdef REMOTE
int g_slice P((int s, long y0, Image *im));
void g_view P((int x, int y, int w, int h, long oy, int a, int b));
void g_drop P((int s));
void g_spin P((int on, int x, int y));
void g_gauge P((int x, int y, int w, int h));
void g_hole P((int x, int y, int w, int h));
#endif
extern int g_bar;
void g_sbar P((long pos, long max, long vis));
int g_open P((char *geom, int *w, int *h));
void g_close P((void));
void g_title P((char *s));
void g_fill P((int x, int y, int w, int h, int c));
void g_invert P((int x, int y, int w, int h));
void g_text P((int x, int y, char *s, int n, int inv));
int g_textw P((char *s, int n));
void g_font P((int *height, int *base));
void g_bits P((int x, int y, int w, int h, unsigned char *bits, int bpl));
long g_colors P((void));
long g_ms P((void));
void g_pix P((int x, int y, int w, int h, unsigned char *pix, int bpl,
	unsigned char *pal));
int g_copy P((int x, int y, int w, int h, int dy));
void g_flush P((void));
int g_event P((Event *e, int wait));
int g_fd P((void));
/* The Mac (mac.c) has cooperative multitasking: Archaic must give the
 * other programs their time. mac_wait: they run, at most t ticks (less
 * when an event comes for Archaic: it goes to g_event's queue).
 * YIELD in long work (img_rows: a picture decodes): mac_wait(0) each
 * 1/15 s. Elsewhere YIELD is nothing. A/UX (AUX) has mac.c too: its
 * Toolbox programs share the Toolbox the same way. mac_sel (A/UX
 * only): mac_wait, which also ends when the file fd can be read (wr 0)
 * or written (wr 1), for nsock.c. */
#ifdef macintosh
#define MACTB
#endif
#ifdef AUX
#define MACTB
void mac_sel P((int fd, int wr, long t));
#endif
#ifdef MACTB
void mac_wait P((long t));
void mac_yield P((void));
#define YIELD mac_yield()
#else
#define YIELD
#endif

/* the network: one of nidris.c (Idris netd), nsock.c (BSD sockets), ...
 * n_read: up to n bytes. wait 1: wait a short time (nsock.c 1/20 s,
 * ntwg.c 1/10 s, nidris.c 1 s), and less when the display has input;
 * wait 0: don't wait. Returns the number of
 * bytes, -2 = nothing yet, 0 = the end, -1 = error. n_open may call
 * ui_poll() while it waits, and gives up when that returns 1. */
int n_open P((char *host, int port, char *err));
int n_read P((int h, char *buf, int n, int wait));
int n_write P((int h, char *buf, int n));
void n_close P((int h));

#ifdef _WIN32
/* ntwin.c, for update.c: the program's file (GetModuleFileName), 0 if
 * none */
int nt_self P((char *s, int n));
#endif

#endif
