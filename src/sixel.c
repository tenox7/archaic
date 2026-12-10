/* sixel.c - Archaic's display on a terminal with sixel graphics: a DEC
 * VT340 (on a serial line, or through a terminal server), DECterm,
 * xterm -ti vt340, mlterm, foot, WezTerm, Windows Terminal ... Run
 * Archaic in the terminal, at a shell of telnet, rlogin, ssh or a serial
 * login: archaic-sixel [url].
 * - Archaic draws into fb.c's screen in memory. g_flush sends the parts
 *   that the terminal does not show yet: for each run of text rows that
 *   changed, the columns that changed, as one sixel image at that place.
 * - At the start Archaic asks the terminal what it can do: DA1 (4 is
 *   sixel, 3 ReGIS), xterm's sizes of the window, the cell and the text
 *   (CSI 14, 16, 18 t), its color registers and largest image
 *   (XTSMGRAPHICS), the mouse in pixels (DECRQM 1016). A terminal that
 *   answers only DA1 is a VT340: 80 x 24 cells of 10 x 20 pixels, 16
 *   colors. One with no 4 in DA1 gets no window ($ARCHAIC_SIXEL=1: it
 *   does anyway).
 * - First DA2 and DA1, then xterm's questions, but not to DECterm
 *   (dxterm; 28 in its DA2): it takes CSI 18 t as DECSLPP, and makes its
 *   window 18 lines high. Its size in pixels (TIOCGWINSZ) is all of its
 *   window, with the menu bar: the cell's height from it is wrong. After a sixel image
 *   DECterm's text cursor is on the row of the pixel under the last
 *   band. So empty images from row 1, each with a CPR (CSI 6 n), give
 *   the cell's height (cellh). Its width is from TIOCGWINSZ. Its ReGIS
 *   is its text, at one scale from the height: [0,0][799,479] is not
 *   its pixels. Archaic sets them (S(A[0,0][w-1,h-1])), and the cross
 *   says where in pixels.
 * - The window is the text rows less the last one: an image that
 *   reached the last row would scroll the screen. The last row says the
 *   keys of this display.
 * - Colors: 16 registers (a VT340) the CGA's 16 colors, 256 or more
 *   (xterm has 1024) the 216 web colors (WRP's 216n is exactly these),
 *   fewer black and white. $ARCHAIC_COLORS: 2, 16 or 256. Register 0
 *   is white and 7 black: a VT340 shares its registers with its text
 *   (its background is 0, its letters 7), and so does DECterm. A VT340
 *   gets the colors once, and its own again at the end: the color table
 *   that it gave at the start (DECRQTSR, CSI 2 ; 2 $ u), else a VT340's
 *   colors. An emulator gets them in each image (xterm's images each
 *   have their own).
 * - After each update a DSR (CSI 5 n), and the next update only after
 *   its answer: the terminal has drawn this one. So a slow line gets the
 *   newest screen, never a queue of old ones.
 * - xterm keeps only its last 16 images, and draws only those on an
 *   expose. So once the screen has been still for 1 s, an emulator (it
 *   answered CSI 14 t ...) gets all of it again as one image, if it had
 *   more than 8 since the last. Ctrl-L: all of it again, now.
 * - The mouse: xterm's (SGR, 1006; in pixels with 1016), buttons, drags
 *   and the wheel. A VT340 has none of these: Ctrl-P shows ReGIS's
 *   cross, the mouse or the arrows move it, and a button or a key
 *   clicks there (Esc: no click). Its middle and right buttons are
 *   Archaic's too.
 * - Keys: raw, as cgi.c reads them. Ctrl-D (and Ctrl-C) quit: Ctrl-Q
 *   and Ctrl-S are XON and XOFF while the line uses them (stty ixon), as
 *   a VT340's does. The arrows, Prev Screen and Next Screen (Page Up,
 *   Page Down), Find and Select (Home, End) scroll. UTF-8 letters come
 *   as Latin-1 (others as ?), a VT340's 8-bit codes as they are.
 * - Standard error goes to /dev/null while the screen is Archaic's, if
 *   it is the terminal.
 * - Builds on a system with termios (TERMIO: termio, System V),
 *   select() and gettimeofday(), with nsock.c and -DSIXEL (archaic.h:
 *   no SYSID, so no updates from the system's build for its window
 *   system): cc -DSIXEL -o archaic main.c html.c http.c gif.c pic.c
 *   update.c fb.c sixel.c nsock.c
 */
#include "fb.h"
#include <fcntl.h>
#include <signal.h>
#include <errno.h>
#include <sys/types.h>
#include <sys/time.h>
#include <sys/ioctl.h>
#ifdef _AIX
#include <sys/select.h>
#endif
#ifdef TERMIO
#include <termio.h>
#else
#include <termios.h>
#endif
#ifndef NOUNISTD
#include <unistd.h>
#endif
#ifdef NOPROTO
char *malloc(), *getenv();
void free(), exit();
int atoi();
#else
#include <stdlib.h>
#endif

#define NQ 32			/* events not given yet */
#define OBSZ 4096		/* bytes to the terminal, at once */
#define IBSZ 512		/* bytes from it */
#define PROBE 3000L		/* ms for the answers at the start */
#define FENCE 60000L		/* ms for DSR's answer, at most */
#define STILL 1000L		/* ms still: an emulator gets all of it */
#define MANY 8			/* images since the last whole one */
#define CW 10			/* a VT340's cell */
#define CH 20
#define NOPIX 0xff000000	/* no pixel of fb is this */

int g_bar = 1;

static int opened;
static int cols = 80, rows = 24;	/* the text */
static int cw, ch;		/* a cell, in pixels */
static int sw, sh;		/* the window */
static int emu;			/* it answered xterm's questions */
static int da, dacl;		/* DA1s that came; its class (62: a VT240) */
static int sixel, regis;	/* DA1 has 4, 3 */
static int regs;		/* color registers */
static int maxw, maxh;		/* the largest image */
static int tw, th, tcw, tch;	/* the window and the cell, as it said */
static int trow, tcol;		/* the text, as it said */
static int da2;			/* DA2's first number: 28 DECterm, 19 a VT340 */
static int mch;			/* the cell's height, as cellh measured it */
static int cprow;		/* the row of a CPR's answer */
static char ctab[IBSZ + 16];	/* its color table at the start, as sixel */
static int pixmouse;		/* SGR reports in pixels (1016) */
static int dsr;			/* it answers DSR */
static int npen;		/* 2, 16 or 216 */
static int preg[256];		/* each pen's register */
static int pr[256], pg[256], pb[256];	/* each pen's color, 0 to 255 */
static unsigned char nearp[4096];	/* 0xRGB (4 bits each): its pen */
static unsigned int *shown;	/* what the terminal shows, as fb */
static unsigned char *band;	/* the pens of 6 rows */
static int dx0, dy0, dx1, dy1;	/* fb's changes, not sent yet */
static int fpend;		/* a DSR waits for its answer */
static long fsent;		/* g_ms() when it went */
static long tchg;		/* g_ms() of the last update */
static int nimg;		/* images since the last whole one */
static int whole;		/* send all of it */
static int defd;		/* a VT340's registers are set */
static int picking;		/* ReGIS's cross is up */
static int wantpick;		/* Ctrl-P: once DSR's answer is here */
static unsigned char pk[64];	/* its report */
static int npk;
static int pickx, picky;	/* where the cross starts */
static int winch;		/* SIGWINCH came */
static int gone;		/* the terminal is gone */
static char ob[OBSZ];
static int on;
static unsigned char ib[IBSZ];
static int il;
static long tin;		/* g_ms() when bytes last came */
static Event q[NQ];
static int nq, iq;
static int mbut;		/* buttons down: 1 left, 2 middle, 4 right */
static int e2 = -1;		/* standard error, while it is /dev/null */
#ifdef TERMIO
static struct termio tsave;
#else
static struct termios tsave;
#endif
static int tsaved;
static int par[16], npar;	/* a CSI's numbers */

/* the CGA's 16 colors, in registers: white in 0, black in 7, the light
 * gray (the CGA's 7) in 15 */
static unsigned char cga[16][3] = {
	{255, 255, 255}, {0, 0, 170}, {0, 170, 0}, {0, 170, 170},
	{170, 0, 0}, {170, 0, 170}, {170, 85, 0}, {0, 0, 0},
	{85, 85, 85}, {85, 85, 255}, {85, 255, 85}, {85, 255, 255},
	{255, 85, 85}, {255, 85, 255}, {255, 255, 85}, {170, 170, 170}
};

/* a VT340's own colors, in percent, for the end */
static char vt340[] = "\033Pq#0;2;0;0;0#1;2;20;20;80#2;2;80;13;13\
#3;2;20;80;20#4;2;80;20;80#5;2;20;80;80#6;2;80;80;20#7;2;53;53;53\
#8;2;26;26;26#9;2;33;33;60#10;2;60;26;26#11;2;33;60;33#12;2;60;33;60\
#13;2;33;60;60#14;2;60;60;33#15;2;80;80;80\033\\";

void g_sbar(pos, max, vis)
long pos, max, vis;
{
}

long g_colors()
{
	return npen >= 216 ? 256L : (long)npen;
}

long g_ms()
{
	struct timeval tv;

	gettimeofday(&tv, (struct timezone *)0);
	return (tv.tv_sec % 1000000L) * 1000L + tv.tv_usec / 1000;
}

int g_fd()
{
	return opened ? 0 : -1;
}

/* ---- to the terminal ---- */

static void oflush()
{
	char *p = ob;
	int n;

	while (on > 0 && !gone) {
		n = write(1, p, on);
		if (n < 0 && errno == EINTR)
			continue;
		if (n <= 0) {
			gone = 1;
			break;
		}
		p += n;
		on -= n;
	}
	on = 0;
}

static void out(s, n)
char *s;
int n;
{
	while (n-- > 0) {
		if (on >= OBSZ)
			oflush();
		ob[on++] = *s++;
	}
}

static void outs(s)
char *s;
{
	int n = 0;

	while (s[n])
		++n;
	out(s, n);
}

static void outn(n)
long n;
{
	static char b[16];

	sprintf(b, "%ld", n);
	outs(b);
}

/* a run of n sixels c: !n when it is shorter */
static void run(n, c)
int n, c;
{
	static char b[1];

	if (n <= 0)
		return;
	b[0] = c;
	if (n > 3) {
		out("!", 1);
		outn((long)n);
		out(b, 1);
	} else
		while (n-- > 0)
			out(b, 1);
}

/* the last row: what this display's keys do */
static void hint()
{
	static char *s;
	int n = 0;

	s = picking ?
		" Point: move the cross (mouse or arrows), click or press a key. Esc: no click" :
		regis ? " Archaic: ^D quit  ^L redraw  ^P point and click" :
		" Archaic: ^D quit  ^L redraw";
	while (s[n] && n < cols - 1)
		++n;
	outs("\033[");
	outn((long)rows);
	outs(";1H\033[K");
	out(s, n);
}

/* ---- colors ---- */

static void pens()
{
	long d, best;
	int i, k, r, g, b, n;

	if (npen >= 216)
		for (k = 0; k < 216; ++k) {
			pr[k] = k / 36 * 51;
			pg[k] = k / 6 % 6 * 51;
			pb[k] = k % 6 * 51;
			preg[k] = k;
		}
	else if (npen >= 16)
		for (k = 0; k < 16; ++k) {
			pr[k] = cga[k][0];
			pg[k] = cga[k][1];
			pb[k] = cga[k][2];
			preg[k] = k;
		}
	else {
		pr[0] = pg[0] = pb[0] = 255;
		pr[1] = pg[1] = pb[1] = 0;
		preg[0] = 0;
		preg[1] = regs >= 8 ? 7 : 1;
	}
	n = npen >= 216 ? 216 : npen;
	for (i = 0; i < 4096; ++i) {
		r = (i >> 8) * 17;
		g = (i >> 4 & 15) * 17;
		b = (i & 15) * 17;
		best = 0x7fffffffL;
		for (k = 0; k < n; ++k) {
			d = 3L * (r - pr[k]) * (r - pr[k]) +
				4L * (g - pg[k]) * (g - pg[k]) +
				2L * (b - pb[k]) * (b - pb[k]);
			if (d < best) {
				best = d;
				nearp[i] = k;
			}
		}
	}
}

#define PEN(v) nearp[((v) >> 12 & 0xf00) | ((v) >> 8 & 0xf0) | ((v) >> 4 & 0xf)]

/* pen k's register, and its color in percent */
static void defpen(k)
int k;
{
	out("#", 1);
	outn((long)preg[k]);
	outs(";2;");
	outn((pr[k] * 100L + 127) / 255);
	out(";", 1);
	outn((pg[k] * 100L + 127) / 255);
	out(";", 1);
	outn((pb[k] * 100L + 127) / 255);
}

/* ---- the images ---- */

/* x0, y0, w x h of fb as one sixel image, at the cursor. P1 9 and
 * "1;1: square pixels. P2 1: a pixel that no color sets stays as it is.
 * Each band of 6 rows: its most common pen fills it, then the others */
static void image(x0, y0, w, h)
int x0, y0, w, h;
{
	static int used[256], cnt[256], lo[256], hi[256], pl[256];
	unsigned int *p;
	unsigned char *b;
	int x, y, j, k, n, np, top, nb, best, bits, c, last, len;

	outs("\033P9;1;0q\"1;1;");
	outn((long)w);
	out(";", 1);
	outn((long)h);
	n = npen >= 216 ? 216 : npen;
	if (!emu && !defd) {		/* a VT340: all of them, once */
		for (k = 0; k < n; ++k)
			defpen(k);
		defd = 1;
	} else if (emu) {		/* the ones of this image */
		for (k = 0; k < n; ++k)
			used[k] = 0;
		for (y = 0; y < h; ++y) {
			p = fb + (long)(y0 + y) * fbw + x0;
			for (x = 0; x < w; ++x)
				used[PEN(p[x])] = 1;
		}
		for (k = 0; k < n; ++k)
			if (used[k])
				defpen(k);
	}
	for (top = 0; top < h; top += 6) {
		nb = h - top < 6 ? h - top : 6;
		np = 0;
		for (j = 0; j < nb; ++j) {
			p = fb + (long)(y0 + top + j) * fbw + x0;
			b = band + j * w;
			for (x = 0; x < w; ++x) {
				k = PEN(p[x]);
				b[x] = k;
				if (cnt[k]++ == 0) {
					pl[np++] = k;
					lo[k] = hi[k] = x;
				} else if (x < lo[k])
					lo[k] = x;
				else if (x > hi[k])
					hi[k] = x;
			}
		}
		best = pl[0];
		for (j = 1; j < np; ++j)
			if (cnt[pl[j]] > cnt[best])
				best = pl[j];
		out("#", 1);
		outn((long)preg[best]);
		run(w, 63 + (1 << nb) - 1);
		for (j = 0; j < np; ++j) {
			k = pl[j];
			cnt[k] = 0;
			if (k == best)
				continue;
			out("$#", 2);
			outn((long)preg[k]);
			run(lo[k], '?');
			last = -1;
			len = 0;
			for (x = lo[k]; x <= hi[k]; ++x) {
				bits = 0;
				for (y = 0, b = band + x; y < nb; ++y, b += w)
					if (*b == k)
						bits |= 1 << y;
				c = 63 + bits;
				if (c == last)
					++len;
				else {
					run(len, last);
					last = c;
					len = 1;
				}
			}
			run(len, last);
		}
		cnt[best] = 0;
		if (top + 6 < h)
			out("-", 1);
	}
	outs("\033\\");
}

/* the text rows ra up to rb, columns of x xa up to xb: an image, there,
 * and the terminal shows it */
static void rect(ra, rb, xa, xb)
int ra, rb, xa, xb;
{
	unsigned int *s, *d;
	int x, y, y0, y1, i;

	xa = xa / cw * cw;
	xb = (xb / cw + 1) * cw;
	if (xb > sw)
		xb = sw;
	y0 = ra * ch;
	y1 = (rb + 1) * ch;
	if (y1 > sh)
		y1 = sh;
	outs("\033[");
	outn((long)ra + 1);
	out(";", 1);
	outn((long)(xa / cw) + 1);
	out("H", 1);
	image(xa, y0, xb - xa, y1 - y0);
	for (y = y0; y < y1; ++y) {
		s = fb + (long)y * fbw + xa;
		d = shown + (long)y * fbw + xa;
		for (i = 0, x = xa; x < xb; ++x, ++i)
			d[i] = s[i];
	}
	++nimg;
}

/* the parts the terminal does not show: an image for each run of text
 * rows that changed, as wide as their changes */
static void update()
{
	unsigned int *s, *d;
	int r, r0, r1, y, ya, yb, x, a, b, ra = -1, rb = 0, xa = 0, xb = 0;
	int any = 0;

	if (whole) {
		dx0 = dy0 = 0;
		dx1 = sw;
		dy1 = sh;
		nimg = 0;
	}
	if (dx0 >= dx1 || dy0 >= dy1)
		return;
	r0 = dy0 / ch;
	r1 = (dy1 - 1) / ch;
	for (r = r0; r <= r1 + 1; ++r) {
		a = sw;
		b = -1;
		if (r <= r1 && whole) {
			a = 0;
			b = sw - 1;
		} else if (r <= r1) {
			ya = r * ch;
			yb = ya + ch > sh ? sh : ya + ch;
			for (y = ya; y < yb; ++y) {
				s = fb + (long)y * fbw;
				d = shown + (long)y * fbw;
				for (x = dx0; x < a && x < dx1; ++x)
					if (s[x] != d[x])
						a = x;
				for (x = dx1 - 1; x > b && x >= dx0; --x)
					if (s[x] != d[x])
						b = x;
			}
		}
		if (b >= a) {
			if (ra < 0) {
				ra = r;
				xa = a;
				xb = b;
			}
			if (a < xa)
				xa = a;
			if (b > xb)
				xb = b;
			rb = r;
			continue;
		}
		if (ra >= 0) {
			rect(ra, rb, xa, xb);
			ra = -1;
			any = 1;
		}
	}
	dx0 = dx1 = dy0 = dy1 = 0;
	if (whole)
		nimg = 1;
	whole = 0;
	if (!any)
		return;
	if (dsr) {
		outs("\033[5n");
		fpend = 1;
		fsent = g_ms();
	}
	tchg = g_ms();
	oflush();
}

static void pick P((void));
static int rd P((long));
static int take P((int));

/* a DSR's answer, a still screen, a fence that waited too long */
static void later()
{
	long t = g_ms();

	if (fpend && t - fsent >= FENCE)
		fpend = 0;
	if (picking || fpend || !opened)
		return;
	if (wantpick) {
		wantpick = 0;
		pick();
		return;
	}
	if (emu && nimg > MANY && t - tchg >= STILL)
		whole = 1;
	if (whole || dx0 < dx1)
		update();
}

void g_flush()
{
	if (fbx0 < fbx1 && fby0 < fby1) {
		if (dx0 >= dx1) {
			dx0 = fbx0;
			dx1 = fbx1;
			dy0 = fby0;
			dy1 = fby1;
		} else {
			if (fbx0 < dx0)
				dx0 = fbx0;
			if (fbx1 > dx1)
				dx1 = fbx1;
			if (fby0 < dy0)
				dy0 = fby0;
			if (fby1 > dy1)
				dy1 = fby1;
		}
	}
	fb_done();
	later();
}

void g_title(s)
char *s;
{
	if (!opened || !emu)
		return;
	outs("\033]2;");
	for (; *s; ++s)
		if ((*s & 0377) >= ' ' && (*s & 0377) != 0177)
			out(s, 1);
	outs("\033\\");
	oflush();
}

/* ---- the screen ---- */

/* the size, from the answers (and $LINES, the tty's size) */
/* DECterm: the cell's height (see the top), or 0. Its cursor goes
 * b * 6 / ch rows down for an empty image of b bands from row 1. The
 * height is in (lo, hi]: each image is as tall as it can be with no
 * scroll (rows - 1 cells of lo), until one whole number is left. */
static int cellh()
{
	static char img[] = "#0!20?";
	double lo = 6.0, hi = 64.0, x;
	long t0;
	int i, j, b;
	char n[16];

	for (i = 0; i < 4 && (int)hi - 1 >= lo; ++i) {
		b = (int)((rows - 1) * lo / 6);
		if (b < 1)
			return 0;
		sprintf(n, "%d", b * 6);
		outs("\033[H\033P9;1;0q\"1;1;20;");
		outs(n);
		for (j = 0; j < b; ++j) {
			outs(img);
			outs(j < b - 1 ? "-" : "\033\\");
		}
		outs("\033[6n");
		oflush();
		cprow = 0;
		t0 = g_ms();
		while (!cprow && !gone && g_ms() - t0 < PROBE) {
			rd(100L);
			while (take(0))
				;
		}
		if (cprow < 2)
			return 0;
		x = b * 6.0 / cprow;	/* cprow - 1 rows down */
		if (x > lo)
			lo = x;
		x = b * 6.0 / (cprow - 1);
		if (x < hi)
			hi = x;
	}
	outs("\033[H");
	return (int)hi > lo ? (int)hi : 0;
}

static void geom()
{
	int xp = 0, yp = 0;
#ifdef TIOCGWINSZ
	static struct winsize ws;

	if (ioctl(0, TIOCGWINSZ, (char *)&ws) >= 0 && ws.ws_col > 0 &&
		ws.ws_row > 0) {
		cols = ws.ws_col;
		rows = ws.ws_row;
		xp = ws.ws_xpixel;
		yp = ws.ws_ypixel;
	}
#endif
	if (trow > 0 && tcol > 0) {
		rows = trow;
		cols = tcol;
	}
	if (tcw > 0 && tch > 0) {
		cw = tcw;
		ch = tch;
	} else if (tw > 0 && th > 0) {
		cw = tw / cols;
		ch = th / rows;
	} else if (mch > 0) {		/* DECterm */
		cw = xp > 0 ? xp / cols : CW;
		ch = mch;
	} else if (xp > 0 && yp > 0) {
		cw = xp / cols;
		ch = yp / rows;
	} else if (dacl == 62) {		/* a VT240: 800 x 240 */
		cw = CW;
		ch = CH / 2;
	} else {
		cw = CW;
		ch = CH;
	}
	if (cw < 1 || ch < 1) {
		cw = CW;
		ch = CH;
	}
	sw = cols * cw;
	sh = (rows - 1) * ch;
	if (maxw > 0 && sw > maxw)
		sw = maxw;
	if (maxh > 0 && sh > maxh)
		sh = maxh;
}

/* fb and the copy of what the terminal shows, at the size */
static int alloc()
{
	long i, n;

	if (fb_size(sw, sh) < 0)
		return -1;
	if (shown)
		free((char *)shown);
	if (band)
		free((char *)band);
	n = (long)sw * sh;
	shown = (unsigned int *)malloc((unsigned)(n * sizeof *shown));
	band = (unsigned char *)malloc((unsigned)(6L * sw));
	if (!shown || !band)
		return -1;
	for (i = 0; i < n; ++i)
		shown[i] = NOPIX;
	whole = 1;
	return 0;
}

static void push(type, x, y, key)
int type, x, y, key;
{
	if (iq >= nq)
		iq = nq = 0;
	if (nq >= NQ)
		return;
	q[nq].type = type;
	q[nq].key = key;
	q[nq].x = x;
	q[nq].y = y;
	q[nq].w = q[nq].h = 0;
	++nq;
}

static int pop(e)
Event *e;
{
	if (iq >= nq)
		return 0;
	e->type = q[iq].type;
	e->key = q[iq].key;
	e->x = q[iq].x;
	e->y = q[iq].y;
	e->w = q[iq].w;
	e->h = q[iq].h;
	++iq;
	return 1;
}

static void onwinch(sig)
int sig;
{
	winch = 1;
#ifdef SIGWINCH
	signal(SIGWINCH, onwinch);
#endif
}

/* a new size of the text: a new window */
static void resized()
{
	int ow = sw, oh = sh;

	tcol = trow = tw = th = 0;	/* the tty's size now */
	maxw = maxh = 0;		/* xterm's largest image was the window */
	if (mch > 0) {			/* DECterm: its font may be new */
		geom();
		mch = cellh();
	}
	geom();
	if (sw == ow && sh == oh)
		return;
	if (alloc() < 0) {
		push(E_QUIT, 0, 0, 0);
		return;
	}
	outs("\033[2J");
	hint();
	oflush();
	push(E_SIZE, 0, 0, 0);
	q[nq - 1].w = sw;
	q[nq - 1].h = sh;
}

static void bye(sig)
int sig;
{
	g_close();
	exit(1);
}

/* ---- from the terminal ---- */

/* wait at most ms (-1: as long as it takes) and read: the bytes */
static int rd(ms)
long ms;
{
	static struct timeval tv;
	fd_set r;
	int n;

	if (il >= IBSZ)
		return 0;
	FD_ZERO(&r);
	FD_SET(0, &r);
	tv.tv_sec = ms < 0 ? 0 : ms / 1000;
	tv.tv_usec = ms < 0 ? 0 : ms % 1000 * 1000L;
	if (select(1, &r, (fd_set *)0, (fd_set *)0,
		ms < 0 ? (struct timeval *)0 : &tv) <= 0)
		return 0;
	n = read(0, (char *)ib + il, IBSZ - il);
	if (n == 0 || (n < 0 && errno != EINTR && errno != EAGAIN)) {
		gone = 1;
		push(E_QUIT, 0, 0, 0);
		return 0;
	}
	if (n < 0)
		return 0;
	il += n;
	tin = g_ms();
	return n;
}

static void eat(n)
int n;
{
	int i;

	for (i = n; i < il; ++i)
		ib[i - n] = ib[i];
	il -= n;
}

static void scrl(y, unit)
int y, unit;
{
	push(E_SCROLL, 0, y, unit);
}

/* ReGIS's cross, for a click where the user points */
static void pick()
{
	if (!regis || picking || !opened)
		return;
	picking = 1;
	npk = 0;
	hint();
	outs("\033P1p");
	if (da2 == 28) {		/* DECterm: in its pixels */
		outs("S(A[0,0][");
		outn((long)(cols * cw - 1));
		out(",", 1);
		outn((long)(rows * ch - 1));
		outs("])");
	}
	outs("P[");
	outn((long)pickx);
	out(",", 1);
	outn((long)picky);
	outs("]R(P(I))");
	oflush();
}

/* ReGIS's report: the code of the button or the key, [x,y], CR */
static void picked()
{
	int i, j, x = 0, y = 0, k = 1;

	picking = 0;
	outs("\033\\");			/* out of ReGIS */
	hint();
	oflush();
	for (i = npk - 1; i >= 0 && pk[i] != '['; --i)
		;
	if (i < 0 || (i == 1 && pk[0] == 033) || i + 1 >= npk ||
		pk[i + 1] < '0' || pk[i + 1] > '9')	/* no place, or Esc */
		return;
	for (j = i + 1; j < npk && pk[j] >= '0' && pk[j] <= '9'; ++j)
		x = x * 10 + pk[j] - '0';
	while (j < npk && pk[j] != ',')
		++j;
	for (++j; j < npk && pk[j] >= '0' && pk[j] <= '9'; ++j)
		y = y * 10 + pk[j] - '0';
	if (i >= 4 && pk[i - 1] == '~' && pk[i - 4] == '2' &&
		pk[i - 3] == '4')
		k = pk[i - 2] == '3' ? 2 : pk[i - 2] == '5' ? 3 : 1;
	pickx = x;
	picky = y;
	if (dacl == 62)			/* ReGIS has 480 rows, a VT240 240 */
		y /= 2;
	if (x >= sw || y >= sh)
		return;
	push(E_DOWN, x, y, k);
	push(E_UP, x, y, k);
}

/* xterm's mouse, SGR: button b at x, y (cells, or pixels with 1016) */
static void mouse(b, x, y, up)
int b, x, y, up;
{
	int k, m;

	if (pixmouse) {
		x -= 1;
		y -= 1;
	} else {
		x = (x - 1) * cw + cw / 2;
		y = (y - 1) * ch + ch / 2;
	}
	if (b & 64) {			/* the wheel */
		if (!up && (b & 3) < 2)
			scrl(b & 1 ? 1 : -1, S_STEP);
		return;
	}
	if (!(b & 32) && !up && y >= sh && !mbut)
		return;			/* the last row: not Archaic's */
	if (x < 0)
		x = 0;
	if (x >= sw)
		x = sw - 1;
	if (y < 0)
		y = 0;
	if (y >= sh)
		y = sh - 1;
	if (b & 32) {			/* it moved */
		if (mbut)
			push(E_MOVE, x, y, 0);
		return;
	}
	k = (b & 3) + 1;
	if (k == 4) {			/* all let go */
		for (k = 1; k <= 3; ++k)
			if (mbut & 1 << (k - 1))
				push(E_UP, x, y, k);
		mbut = 0;
		return;
	}
	m = 1 << (k - 1);
	if (!up) {
		mbut |= m;
		push(E_DOWN, x, y, k);
	} else if (mbut & m) {
		mbut &= ~m;
		push(E_UP, x, y, k);
	}
}

/* a CSI: its first byte (? < or 0), numbers, last byte before the
 * final (an intermediate such as $), and the final */
static void csi(pfx, mid, fin)
int pfx, mid, fin;
{
	int i, p0 = npar > 0 ? par[0] : 0;

	switch (fin) {
	case 'c':
		if (pfx == '>' && npar > 0)
			da2 = p0;
		if (pfx != '?')
			return;
		++da;
		dacl = p0;
		for (i = 1; i < npar; ++i) {
			if (par[i] == 4)
				sixel = 1;
			if (par[i] == 3)
				regis = 1;
		}
		return;
	case 't':
		if (npar < 3)
			return;
		emu = 1;
		if (p0 == 4) {
			th = par[1];
			tw = par[2];
		} else if (p0 == 6) {
			tch = par[1];
			tcw = par[2];
		} else if (p0 == 8) {
			trow = par[1];
			tcol = par[2];
		}
		return;
	case 'S':
		if (pfx != '?' || npar < 3 || par[1] != 0)
			return;
		emu = 1;
		if (p0 == 1)
			regs = par[2];
		else if (p0 == 2 && npar >= 4) {
			maxw = par[2];
			maxh = par[3];
		}
		return;
	case 'y':
		if (pfx == '?' && mid == '$' && p0 == 1016 && npar > 1 &&
			(par[1] == 1 || par[1] == 2))
			pixmouse = 1;
		return;
	case 'R':
		if (pfx == 0 && npar >= 2)
			cprow = p0;
		return;
	case 'n':
		if (p0 == 0 && pfx == 0) {
			dsr = 1;
			fpend = 0;
		}
		return;
	case 'M':
	case 'm':
		if (pfx == '<' && npar >= 3)
			mouse(par[0], par[1], par[2], fin == 'm');
		return;
	}
	if (pfx || mid)
		return;
	switch (fin) {
	case 'A':
		scrl(-1, S_STEP);
		return;
	case 'B':
		scrl(1, S_STEP);
		return;
	case 'H':
		scrl(0, S_TO);
		return;
	case 'F':
		scrl(0x7fff, S_TO);
		return;
	case '~':
		switch (p0) {
		case 1:			/* Find, Home */
		case 7:
			scrl(0, S_TO);
			return;
		case 4:			/* Select, End */
		case 8:
			scrl(0x7fff, S_TO);
			return;
		case 5:			/* Prev Screen, Page Up */
			scrl(-1, S_PAGE);
			return;
		case 6:
			scrl(1, S_PAGE);
			return;
		case 3:			/* Remove, Delete */
			push(E_KEY, 0, 0, 0177);
			return;
		}
	}
}

/* the CSI at ib + i (after ESC [ or 0x9b): its length from ib, 0 if it
 * is not all here */
static int csilen(i)
int i;
{
	int j, pfx = 0, mid = 0, c;

	npar = 0;
	par[0] = 0;
	if (i < il && ib[i] >= '<' && ib[i] <= '?')
		pfx = ib[i++];
	for (j = i; j < il; ++j) {
		c = ib[j];
		if (c >= '0' && c <= '9') {
			if (npar == 0)
				npar = 1;
			if (par[npar - 1] < 100000)
				par[npar - 1] = par[npar - 1] * 10 + c - '0';
		} else if (c == ';' || c == ':') {
			if (npar == 0)
				npar = 1;
			if (npar < 16)
				par[npar++] = 0;
		} else if (c >= ' ' && c <= '/')
			mid = c;
		else if (c >= '@' && c <= '~') {
			if (c == 'M' && !pfx && npar == 0) {	/* X10 */
				if (j + 3 >= il)
					return 0;
				i = pixmouse;	/* X10's are cells */
				pixmouse = 0;
				mouse(ib[j + 1] - 32, ib[j + 2] - 32,
					ib[j + 3] - 32, 0);
				pixmouse = i;
				return j + 4;
			}
			csi(pfx, mid, c);
			return j + 1;
		} else
			return j + 1;	/* not a CSI: drop it */
	}
	return 0;
}

/* one key, sequence or answer off the front of ib: 1 if it took one, 0
 * if ib has none (or a part of one: end 1 takes it as it is) */
/* a DCS from the terminal, ib[2] up to n: DECCTR (2 $ s), the color
 * table, as Pc;Pu;Px;Py;Pz/...: sixel's colors are the same */
static void dcs(n)
int n;
{
	int i, j;

	if (n < 5 || ib[2] != '2' || ib[3] != '$' || ib[4] != 's')
		return;
	scopy(ctab, "\033Pq#", 8);
	j = 4;
	for (i = 5; i < n && j < IBSZ; ++i)
		ctab[j++] = ib[i] == '/' ? '#' : ib[i];
	if (j > 4 && ctab[j - 1] == '#')
		--j;
	ctab[j++] = 033;
	ctab[j++] = '\\';
	ctab[j] = 0;
}

static int take(end)
int end;
{
	int c, n, i, u;

	if (il <= 0)
		return 0;
	c = ib[0];
	if (picking) {
		if (npk < (int)sizeof pk)
			pk[npk++] = c;
		eat(1);
		if (c == '\r' || npk >= (int)sizeof pk)
			picked();
		return 1;
	}
	if (c == 033 || c == 0233 || c == 0217) {
		i = c == 033 ? 2 : 1;
		if (c == 033 && il < 2) {
			if (!end)
				return 0;
			eat(1);
			push(E_KEY, 0, 0, 033);
			return 1;
		}
		if (c == 0233 || ib[1] == '[') {
			n = csilen(i);
			if (n == 0) {
				if (!end)
					return 0;
				n = il;	/* broken: drop it */
			}
			eat(n);
			return 1;
		}
		if (c == 033 && ib[1] == 'P') {	/* DCS: the color table */
			for (n = 2; n < il && !(ib[n] == '\\' &&
				ib[n - 1] == 033); ++n)
				;
			if (n < il) {
				dcs(n - 1);
				eat(n + 1);
				return 1;
			}
			if (!end && il < IBSZ)
				return 0;
		}
		if (c == 0217 || ib[1] == 'O') {	/* SS3 */
			if (il <= i) {
				if (!end)
					return 0;
				eat(il);
				return 1;
			}
			switch (ib[i]) {
			case 'A':
				scrl(-1, S_STEP);
				break;
			case 'B':
				scrl(1, S_STEP);
				break;
			case 'H':
				scrl(0, S_TO);
				break;
			case 'F':
				scrl(0x7fff, S_TO);
				break;
			case 'M':		/* Enter on the keypad */
				push(E_KEY, 0, 0, '\r');
				break;
			}
			eat(i + 1);
			return 1;
		}
		eat(1);				/* Esc and a key: both */
		push(E_KEY, 0, 0, 033);
		return 1;
	}
	if (c >= 0302 && c <= 0364) {		/* UTF-8 */
		n = c >= 0360 ? 4 : c >= 0340 ? 3 : 2;
		for (i = 1; i < n && i < il && (ib[i] & 0300) == 0200; ++i)
			;
		if (i < n && i >= il && !end)
			return 0;
		if (i == n) {
			u = c & (n == 2 ? 037 : n == 3 ? 017 : 07);
			for (i = 1; i < n; ++i)
				u = u << 6 | (ib[i] & 077);
			eat(n);
			push(E_KEY, 0, 0, u < 256 ? u : '?');
			return 1;
		}
	}
	eat(1);
	switch (c) {
	case 'C' - 64:
	case 'D' - 64:
		push(E_QUIT, 0, 0, 0);
		return 1;
	case 'L' - 64:
		whole = 1;
		defd = 0;
		fpend = 0;
		hint();
		later();
		oflush();
		return 1;
	case 'P' - 64:
		if (regis) {
			wantpick = 1;
			later();
			return 1;
		}
		break;
	case '\n':
		c = '\r';
		break;
	}
	push(E_KEY, 0, 0, c);
	return 1;
}

/* ---- the window ---- */

/* wait for the answers, until n DA1s came */
static void await(n)
int n;
{
	long t0;

	oflush();
	t0 = g_ms();
	while (da < n && !gone && g_ms() - t0 < PROBE) {
		rd(100L);
		while (take(0))
			;
	}
}

int g_open(geom0, w, h)
char *geom0;
int *w, *h;
{
#ifdef TERMIO
	static struct termio t;
#else
	static struct termios t;
#endif
	static char ask[] = "\033[14t\033[16t\033[18t\033[?1;1;0S\033[?2;1;0S\
\033[?1016$p\033[5n\033[c";
	char *s;
	int gw, gh, x, y, fd;

	if (!isatty(0) || !isatty(1)) {
		fprintf(stderr, "archaic: run it in a terminal with sixel graphics\n");
		return -1;
	}
#ifdef TERMIO
	if (ioctl(0, TCGETA, &tsave) < 0)
		return -1;
#else
	if (tcgetattr(0, &tsave) < 0)
		return -1;
#endif
	tsaved = 1;
	t = tsave;
	t.c_iflag &= ~(ICRNL | INLCR | IGNCR | ISTRIP);	/* not IXON */
	t.c_oflag &= ~OPOST;
	t.c_lflag &= ~(ICANON | ECHO | ISIG);
#ifdef IEXTEN
	t.c_lflag &= ~IEXTEN;
#endif
	t.c_cc[VMIN] = 1;
	t.c_cc[VTIME] = 0;
#ifdef TERMIO
	ioctl(0, TCSETAW, &t);
#else
	tcsetattr(0, TCSADRAIN, &t);
#endif
	signal(SIGTERM, bye);
	signal(SIGINT, bye);
	signal(SIGQUIT, bye);
#ifdef SIGWINCH
	signal(SIGWINCH, onwinch);
#endif
	/* what is it? (DA2, DA1); what can it do? (xterm's questions, not
	 * to DECterm); a VT340 or DECterm: its colors. DA1 last each time */
	outs("\033[>c\033[c");
	x = 1;
	await(x);
	if (da && da2 != 28) {
		outs(ask);
		await(++x);
	}
	if (da && !emu) {
		outs("\033[2;2$u\033[c");
		await(++x);
	}
	nq = iq = 0;			/* keys typed meanwhile */
	il = 0;
	s = getenv("ARCHAIC_SIXEL");
	if (!sixel && !(s && *s == '1')) {
		g_close();
		fprintf(stderr, da ?
			"archaic: the terminal has no sixel graphics (no 4 in its DA1). xterm: xterm -ti vt340\n" :
			"archaic: the terminal did not answer (DA1)\n");
		return -1;
	}
	if (regs <= 0)
		regs = dacl == 62 ? 4 : 16;
	s = getenv("ARCHAIC_COLORS");
	x = s ? atoi(s) : regs;
	npen = x >= 256 ? 216 : x >= 16 ? 16 : 2;
	if (npen > regs)
		npen = regs >= 16 ? 16 : 2;
	pens();
	if (da2 == 28 && tch <= 0 && th <= 0) {
		geom();			/* rows */
		mch = cellh();
	}
	geom();
	gw = sw;
	gh = sh;
	if (geom0 && *geom0) {		/* smaller, not larger */
		fb_geom(geom0, &gw, &gh, &x, &y);
		if (gw > 0 && gw < sw)
			sw = gw;
		if (gh > 0 && gh < sh)
			sh = gh;
	}
	if (alloc() < 0) {
		g_close();
		fprintf(stderr, "archaic: no memory\n");
		return -1;
	}
	opened = 1;
	if (isatty(2)) {		/* the screen is Archaic's */
		e2 = dup(2);
		fd = open("/dev/null", O_WRONLY);
		if (e2 >= 0 && fd >= 0)
			dup2(fd, 2);
		if (fd >= 0)
			close(fd);
	}
	outs("\033[?25l\033[H\033[2J");
	if (emu) {
		outs("\033[?1000h\033[?1002h\033[?1006h");
		if (pixmouse)
			outs("\033[?1016h");
	}
	hint();
	oflush();
	*w = sw;
	*h = sh;
	return 0;
}

void g_close()
{
	if (opened) {
		if (picking)
			outs("\033\\");
		if (emu)
			outs("\033[?1016l\033[?1006l\033[?1002l\033[?1000l");
		if (defd)
			outs(ctab[0] ? ctab : vt340);
		outs("\033[0m\033[H\033[2J\033[?25h");
		oflush();
		opened = 0;
	}
	if (tsaved)
#ifdef TERMIO
		ioctl(0, TCSETAW, &tsave);
#else
		tcsetattr(0, TCSADRAIN, &tsave);
#endif
	tsaved = 0;
	if (e2 >= 0) {
		dup2(e2, 2);
		close(e2);
		e2 = -1;
	}
}

/* wait 0: don't wait, 1: wait for an event, 2: wait at most 1/10 s */
int g_event(e, wait)
Event *e;
int wait;
{
	long t0 = g_ms(), left;

	for (;;) {
		if (winch) {
			winch = 0;
			resized();
		}
		while (iq >= nq && take(0))
			;
		if (pop(e))
			return 1;
		if (il > 0 && g_ms() - tin >= 100L) {
			take(1);		/* a lone Esc, a broken sequence */
			if (pop(e))
				return 1;
		}
		later();
		if (gone) {
			e->type = E_QUIT;
			return 1;
		}
		if (wait == 0) {
			if (rd(0L) > 0)
				continue;
			return 0;
		}
		left = wait == 2 ? 100L - (g_ms() - t0) : -1L;
		if (wait == 2 && left <= 0)
			return 0;
		if (il > 0 && (left < 0 || left > 100L))
			left = 100L;	/* the rest of a sequence, or Esc */
		if ((fpend || (emu && nimg > MANY)) && (left < 0 || left > 250L))
			left = 250L;	/* later() has work */
		rd(left);
	}
}
