/* mgr.c - Archaic's display for MGR, Bellcore's window system, as on
 * SCO XENIX 386 2.3.4 (MGR 0.69 with the XENIX patches): black and
 * white.
 *
 * An MGR window is a terminal: Archaic talks to MGR on its standard
 * input and output, with MGR's escape codes (lib/window.h in MGR's
 * sources). Run it in an MGR window: archaic [url].
 * - Archaic keeps the window's pixels in memory, 1 bit each (scr), and
 *   sends what changed in g_flush, as bitmaps: ESC w,h,x,y,n D and n
 *   bytes, rows of 16-bit words, the high bit of the first byte on the
 *   left. On XENIX's VGA a 1 is lit (white), so they go with the raster
 *   op ~SRC (3) in a window that is not white on black (M_WOB is set off).
 * - MGR writes a 0 byte after the n bytes of a bitmap, one byte past
 *   its buffer, and that breaks its heap: MGR hangs, and its watchdog
 *   kills it. So each row Archaic sends ends in a byte of padding (the
 *   width is 8 mod 16), and it sends one byte less: the 0 goes there.
 * - Text: the X11 6x13 font (font6x13.h), drawn into scr.
 * - A scroll moves the pixels with MGR's blit (ESC x,y,w,h,xs,ys b).
 * - The mouse: the left button is MGR's own menu. The right one (MGR's
 *   button 1) clicks, the middle one (button 2) is Archaic's right
 *   button: it scrolls. They come as the events Archaic asks for (ESC
 *   n,len e text): \001, a letter, the place (%p), \n. MGR sends no
 *   motion: the elevator moves where the button is let go.
 * - Keys come as the console sends them: the arrows, Page Up, Page Down,
 *   Home and End as ESC [ A ... Esc alone is a key once nothing has
 *   followed it for 1/10 s.
 * - The window: Archaic draws in the MGR window it runs in;
 *   =WxH+X+Y reshapes it. MGR's reshape and redraw (its menu) come as
 *   events. M_BACKGROUND: a covered window is drawn too. At the end the
 *   window gets back its text, place and size (push and pop).
 *
 * Minix 2.0 on the Atari ST (MINIXST, mkminixst's build), our port of MGR
 * 0.69: a 1 is black, the rows of a bitmap are whole bytes, with no
 * padding, and D takes the depth before n. Minix has no select(): its
 * kernel has MSIOWAIT (sys/mouse.h), made for MGR, which waits for a
 * terminal with a time limit. The window is the whole screen (640 x 400)
 * when no size is given.
 */
#include "archaic.h"
#include "font6x13.h"
#include <sys/types.h>
#ifdef MINIXST
#include <sys/ioctl.h>
#include <sys/mouse.h>		/* MSIOWAIT */
#include <sys/times.h>
#include <termios.h>
#include <unistd.h>
#else
#include <sys/select.h>		/* XENIX: struct timeval */
#include <sys/timeb.h>
#include <termio.h>
#endif
#include <signal.h>

#ifdef NOPROTO
char *malloc(), *getenv();
void free();
#else
#include <stdlib.h>
#endif

#define NDIRTY 6		/* changed parts kept apart */
#define BAND 8192		/* bytes in one bitmap download, at most */
#ifdef MINIXST
#define OP_DRAW 12		/* the raster op of a download: SRC */
#define termio termios
#define TGET(t) tcgetattr(0, t)
#define TSET(t) tcsetattr(0, TCSADRAIN, t)
#else
#define OP_DRAW 3		/* the raster op of a download: ~SRC */
#define TGET(t) ioctl(0, TCGETA, t)
#define TSET(t) ioctl(0, TCSETAW, t)
#endif
#define OP_COPY 12		/* SRC: the blit of a scroll */
/* what Archaic pushes: menus, events, font, cursor, place, contents,
 * flags, text region */
#define PUSH (0x001 | 0x002 | 0x004 | 0x008 | 0x020 | 0x040 | 0x080 | 0x200)

int g_bar = 1;

static int ww, wh;		/* the window's inside */
static int bdr = 5;		/* MGR's border: %p counts from its outside */
static int bpl;			/* bytes in a row of scr */
static unsigned char *scr;	/* the window: 1 bit a pixel, 1 black */
static int nd;			/* changed parts: x0 <= x < x1 */
static int dx0[NDIRTY], dy0[NDIRTY], dx1[NDIRTY], dy1[NDIRTY];
static int curop = -1;		/* the window's raster op, as Archaic set it */
static int opened;
static struct termio tsave;
static int tsaved;
static unsigned char ob[4096];	/* to MGR */
static int on;
static unsigned char ib[512];	/* from MGR */
static int il;
static long tin;		/* g_ms() when bytes last came */
static char nb[80];

void g_sbar(pos, max, vis)
long pos, max, vis;
{
}

/* black and white only: no colors, so Archaic never calls g_pix */
long g_colors()
{
	return 2L;
}

void g_pix(x, y, w, h, pix, bpl, pal)
int x, y, w, h, bpl;
unsigned char *pix, *pal;
{
}

/* MGR has no titles */
void g_title(s)
char *s;
{
}

static void oflush()
{
	int k, i = 0;

	while (i < on) {
		k = write(1, (char *)ob + i, on - i);
		if (k <= 0)
			break;
		i += k;
	}
	on = 0;
}

static void oput(s, n)
unsigned char *s;
int n;
{
	while (n > 0) {
		if (on >= (int)sizeof ob)
			oflush();
		ob[on++] = *s++;
		--n;
	}
}

static void ostr(s)
char *s;
{
	int n = 0;

	while (s[n])
		++n;
	oput((unsigned char *)s, n);
}

/* the window's raster op */
static void setop(op)
int op;
{
	if (op == curop)
		return;
	sprintf(nb, "\033%db", op);
	ostr(nb);
	curop = op;
}

/* event n sends text s to Archaic */
static void ev(n, s)
int n;
char *s;
{
	int k = 0;

	while (s[k])
		++k;
	sprintf(nb, "\033%d,%de", n, k);
	ostr(nb);
	ostr(s);
}

#ifdef MINIXST
/* Minix: 60 ticks a second */
long g_ms()
{
	static struct tms tb;
	static long t0 = -1;
	long t = (long)times(&tb);

	if (t0 < 0)
		t0 = t;
	return (t - t0) * 50L / 3;
}

/* wait at most ms (-1: as long as it takes) for bytes from MGR: 1 if there
 * are some. Also nminix.c's wait: the network's time to work */
int mgr_wait(ms)
long ms;
{
	static struct ms_wait w;

	w.mw_time = ms < 0 ? -1L : (ms * 6 + 99) / 100;
	w.mw_ptys = 0;
	w.mw_cons = w.mw_rs = w.mw_mouse = 0;
	w.mw_self = 1;
	return ioctl(0, MSIOWAIT, &w) > 0;
}
#else
long g_ms()
{
	static struct timeb tb;
	static long t0 = -1;

	ftime(&tb);
	if (t0 < 0)
		t0 = (long)tb.time;
	return ((long)tb.time - t0) * 1000L + tb.millitm;
}
#endif

/* wait at most ms (-1: as long as it takes) for bytes from MGR, and
 * read them into ib. The number read, 0 for none */
static int rd(ms)
long ms;
{
#ifndef MINIXST
	static struct timeval tv;
	int m = 1;
#endif
	int n;

	if (il >= (int)sizeof ib)
		return 0;
#ifdef MINIXST
	if (!mgr_wait(ms))
		return 0;
#else
	tv.tv_sec = ms < 0 ? 0 : ms / 1000;
	tv.tv_usec = ms < 0 ? 0 : ms % 1000 * 1000L;
	if (select(1, &m, (int *)0, (int *)0, ms < 0 ? (struct timeval *)0 :
		&tv) <= 0 || !(m & 1))
		return 0;
#endif
	n = read(0, (char *)ib + il, (int)sizeof ib - il);
	if (n <= 0)
		return 0;
	il += n;
	tin = g_ms();
	return n;
}

/* take n bytes off the front of ib */
static void eat(n)
int n;
{
	int i;

	for (i = n; i < il; ++i)
		ib[i - n] = ib[i];
	il -= n;
}

/* the numbers in s up to the end: up to max of them in v; how many */
static int nums(s, e, v, max)
unsigned char *s, *e;
int *v, max;
{
	int n = 0, neg;

	while (s < e && n < max) {
		while (s < e && !(*s >= '0' && *s <= '9') && *s != '-')
			++s;
		if (s >= e)
			break;
		neg = *s == '-';
		if (neg)
			++s;
		v[n] = 0;
		while (s < e && *s >= '0' && *s <= '9')
			v[n] = v[n] * 10 + *s++ - '0';
		if (neg)
			v[n] = -v[n];
		++n;
	}
	return n;
}

/* ask MGR (ESC n I) and wait at most 2 s for its answer: a line that
 * starts with a letter or a digit, and has at least k numbers. The
 * numbers go in v; -1 if no answer */
static int ask(n, v, k)
int n, *v, k;
{
	unsigned char *s;
	long t = g_ms();
	int i, j, c;

	sprintf(nb, "\033%dI", n);
	ostr(nb);
	oflush();
	for (;;) {
		for (i = 0; i < il; ++i) {
			if (i > 0 && ib[i - 1] != '\n')
				continue;
			c = ib[i];
			if (!(c >= '0' && c <= '9' || c >= 'a' && c <= 'z' ||
				c >= 'A' && c <= 'Z'))
				continue;
			for (j = i; j < il && ib[j] != '\n'; ++j)
				;
			if (j >= il)
				break;
			s = ib + i;
			if (!(c >= '0' && c <= '9'))	/* G_SYSTEM: the host first */
				while (s < ib + j && *s != ' ')
					++s;
			if (nums(s, ib + j, v, 8) >= k) {
				for (++j; j < il; ++j)
					ib[i++] = ib[j];
				il = i;
				return 0;
			}
		}
		if (g_ms() - t > 2000L)
			return -1;
		rd(200L);
	}
}

/* the size of the window's inside from MGR (G_COORDS) */
static int coords(v)
int *v;
{
	if (ask(4, v, 4) < 0)
		return -1;
	if (v[2] < 1)
		v[2] = 1;
	if (v[3] < 1)
		v[3] = 1;
	return 0;
}

/* all of the window has changed */
static void all()
{
	nd = 1;
	dx0[0] = dy0[0] = 0;
	dx1[0] = ww;
	dy1[0] = wh;
}

/* scr for a window of w x h, all white */
static int newscr(w, h)
int w, h;
{
	unsigned char *p;
	int b = (w + 7) / 8 + 4;

	p = (unsigned char *)malloc((unsigned)((long)b * h));
	if (!p)
		return -1;
	pic_wipe(p, (long)b * h);
	if (scr)
		free((char *)scr);
	scr = p;
	bpl = b;
	ww = w;
	wh = h;
	all();
	return 0;
}

/* cut x, y, w, h to the window and mark it changed; 0 if nothing is left */
static int clip(x, y, w, h)
int *x, *y, *w, *h;
{
	long best = -1, a;
	int i, k = 0, x0, y0, x1, y1;

	if (*x < 0) {
		*w += *x;
		*x = 0;
	}
	if (*y < 0) {
		*h += *y;
		*y = 0;
	}
	if (*x + *w > ww)
		*w = ww - *x;
	if (*y + *h > wh)
		*h = wh - *y;
	if (*w <= 0 || *h <= 0)
		return 0;
	x0 = *x;
	y0 = *y;
	x1 = x0 + *w;
	y1 = y0 + *h;
	for (i = 0; i < nd; ++i)	/* one it touches: both in one */
		if (x0 <= dx1[i] && dx0[i] <= x1 && y0 <= dy1[i] && dy0[i] <= y1)
			break;
	if (i == nd && nd < NDIRTY) {
		dx0[nd] = x0;
		dy0[nd] = y0;
		dx1[nd] = x1;
		dy1[nd] = y1;
		++nd;
		return 1;
	}
	if (i == nd)			/* no room: the one that grows least */
		for (i = 0; i < nd; ++i) {
			a = (long)((x1 > dx1[i] ? x1 : dx1[i]) -
				(x0 < dx0[i] ? x0 : dx0[i])) *
				((y1 > dy1[i] ? y1 : dy1[i]) -
				(y0 < dy0[i] ? y0 : dy0[i])) -
				(long)(dx1[i] - dx0[i]) * (dy1[i] - dy0[i]);
			if (best < 0 || a < best) {
				best = a;
				k = i;
			}
		}
	else
		k = i;
	if (x0 < dx0[k])
		dx0[k] = x0;
	if (y0 < dy0[k])
		dy0[k] = y0;
	if (x1 > dx1[k])
		dx1[k] = x1;
	if (y1 > dy1[k])
		dy1[k] = y1;
	return 1;
}

/* send rows y0 up to y1 - 1, pixels x0 up to x1 - 1 of scr to MGR */
static void putrect(x0, y0, x1, y1)
int x0, y0, x1, y1;
{
#ifndef MINIXST
	static unsigned char z[1];
#endif
	int bx = x0 & ~7, w, rb, rows, n, y, k;

	w = x1 - bx;
#ifdef MINIXST
	rb = (w + 7) / 8;		/* bytes in a row */
#else
	w = (w + 7) / 16 * 16 + 8;	/* 8 mod 16: the last byte is padding */
	rb = (w + 15) / 16 * 2;		/* bytes in a row */
#endif
	rows = BAND / rb;
	if (rows < 1)
		rows = 1;
	setop(OP_DRAW);
	for (y = y0; y < y1; y += n) {
		n = y1 - y < rows ? y1 - y : rows;
#ifdef MINIXST
		sprintf(nb, "\033%d,%d,%d,%d,1,%dD", w, n, bx, y, rb * n);
		ostr(nb);
		for (k = 0; k < n; ++k)
			oput(scr + (long)(y + k) * bpl + bx / 8, rb);
#else
		sprintf(nb, "\033%d,%d,%d,%d,%dD", w, n, bx, y, rb * n - 1);
		ostr(nb);
		for (k = 0; k < n; ++k) {
			oput(scr + (long)(y + k) * bpl + bx / 8, rb - 1);
			if (k < n - 1)
				oput(z, 1);
		}
#endif
	}
}

void g_flush()
{
	int i;

	for (i = 0; i < nd; ++i)
		putrect(dx0[i], dy0[i], dx1[i], dy1[i]);
	nd = 0;
	oflush();
}

/* bits x0 up to x1 - 1 of row p: 0 clear (white), 1 set (black), 2 invert */
static void span(p, x0, x1, c)
unsigned char *p;
int x0, x1, c;
{
	unsigned m;
	int a = x0 >> 3, b = (x1 - 1) >> 3, i;

	if (x1 <= x0)
		return;
	for (i = a; i <= b; ++i) {
		m = 0xff;
		if (i == a)
			m &= 0xff >> (x0 & 7);
		if (i == b)
			m &= 0xff << (7 - ((x1 - 1) & 7)) & 0xff;
		if (c == 0)
			p[i] &= ~m;
		else if (c == 1)
			p[i] |= m;
		else
			p[i] ^= m;
	}
}

void g_fill(x, y, w, h, c)
int x, y, w, h, c;
{
	int j;

	if (!clip(&x, &y, &w, &h))
		return;
	for (j = 0; j < h; ++j)
		span(scr + (long)(y + j) * bpl, x, x + w, c ? 1 : 0);
}

void g_invert(x, y, w, h)
int x, y, w, h;
{
	int j;

	if (!clip(&x, &y, &w, &h))
		return;
	for (j = 0; j < h; ++j)
		span(scr + (long)(y + j) * bpl, x, x + w, 2);
}

/* n bits from s, starting at bit sx, to row d at bit dx. One shift by
 * a variable in a statement: XENIX's cc got d[0] & ~(m >> dx) | v >> dx
 * wrong (d[0] stayed 0) */
static void bitrow(d, dx, s, sx, n)
unsigned char *d, *s;
int dx, sx, n;
{
	unsigned v, m, w, mw;
	int k, sh;

	d += dx >> 3;
	dx &= 7;
	s += sx >> 3;
	sx &= 7;
	if (dx == 0 && sx == 0) {	/* both on a byte: whole bytes */
		for (; n >= 8; n -= 8)
			*d++ = *s++;
		if (n > 0) {
			m = 0xff00;
			m >>= n;
			m &= 0xff;
			*d = *d & ~m | *s & m;
		}
		return;
	}
	sh = 8 - dx;
	while (n > 0) {
		k = n < 8 ? n : 8;
		v = s[0];
		v <<= sx;
		if (sx + k > 8)
			v |= s[1] >> (8 - sx);
		++s;
		m = 0xff00;		/* the k bits, at the left of a byte */
		m >>= k;
		m &= 0xff;
		v &= m;
		w = v << sh;		/* the bits and the mask in d[0] and d[1] */
		mw = m << sh;
		d[0] = d[0] & ~(mw >> 8) | w >> 8;
		if (dx + k > 8)
			d[1] = d[1] & ~mw | w & 0xff;
		++d;
		n -= k;
	}
}

/* rows of 1-bit pixels, 1 black, the high bit on the left */
void g_bits(x, y, w, h, bits, bpr)
int x, y, w, h, bpr;
unsigned char *bits;
{
	int j, x0 = x, y0 = y, cw = w, ch = h;

	if (!clip(&x0, &y0, &cw, &ch))
		return;
	for (j = y0 - y; j < y0 - y + ch; ++j)
		bitrow(scr + (long)(y + j) * bpl, x0, bits + (long)j * bpr,
			x0 - x, cw);
}

/* each character fills its cell: the text and its background */
void g_text(x, y, s, n, inv)
int x, y, n, inv;
char *s;
{
	static unsigned char g[1];
	unsigned char *f;
	int k, r, cx, x0 = x, y0 = y, w = n * FONTW, h = FONTH, a, b;

	if (!clip(&x0, &y0, &w, &h))
		return;
	for (k = 0; k < n; ++k) {
		cx = x + k * FONTW;
		a = cx < 0 ? -cx : 0;		/* the part in the window */
		b = cx + FONTW > ww ? ww - cx : FONTW;
		if (b <= a)
			continue;
		f = font6x13[s[k] & 0377];
		for (r = y0 - y; r < y0 - y + h; ++r) {
			g[0] = inv ? ~f[r] : f[r];
			bitrow(scr + (long)(y + r) * bpl, cx + a, g, a, b - a);
		}
	}
}

int g_textw(s, n)
char *s;
int n;
{
	return n * FONTW;
}

void g_font(height, base)
int *height, *base;
{
	*height = FONTH;
	*base = FONTA;
}

/* x, y, w, h moved dy rows down (up if dy < 0): by MGR's blit, and in scr */
int g_copy(x, y, w, h, dy)
int x, y, w, h, dy;
{
	unsigned char *s, *d;
	int a = y, b = y + h, j, x1 = x + w, n;

	if (a < 0)
		a = 0;
	if (a + dy < 0)
		a = -dy;
	if (b > wh)
		b = wh;
	if (b + dy > wh)
		b = wh - dy;
	if (x < 0)
		x = 0;
	if (x1 > ww)
		x1 = ww;
	n = x1 - x;
	if (dy == 0 || b <= a || n <= 0)
		return 1;
	g_flush();		/* MGR has the pixels it moves */
	setop(OP_COPY);
	sprintf(nb, "\033%d,%d,%d,%d,%d,%db", x, a + dy, n, b - a, x, a);
	ostr(nb);
	for (j = 0; j < b - a; ++j) {	/* down: the last row first */
		s = scr + (long)(dy > 0 ? b - 1 - j : a + j) * bpl;
		d = s + (long)dy * bpl;
		bitrow(d, x, s, x, n);
	}
	return 1;
}

/* the window's tty; none with no window (-t): XENIX's select() fails
 * on a pipe */
int g_fd()
{
	return opened ? 0 : -1;
}

/* the window's set up for Archaic: modes, events, no cursor */
static void setup()
{
	/* M_ABS (pixels), M_BACKGROUND (drawn while covered), not M_WOB
	 * (1 lit) */
	ostr("\0337S\0333S\0331s\0339h");
	curop = -1;
	ev(1, "\001d%p\n");		/* right button down, up */
	ev(-1, "\001u%p\n");
	ev(2, "\001m%p\n");		/* middle button */
	ev(-2, "\001v%p\n");
	ev(5, "\001s\n");		/* reshaped */
	ev(6, "\001r\n");		/* redraw */
}

static void bye(sig)
int sig;
{
	g_close();
	exit(1);
}

static char *num(s, v)
char *s;
int *v;
{
	for (*v = 0; *s >= '0' && *s <= '9'; ++s)
		*v = *v * 10 + *s - '0';
	return s;
}

int g_open(geom, w, h)
char *geom;
int *w, *h;
{
	static struct termio t;
	static int v[8];
	int gw, gh, gx, gy, f = 0, neg;
	char *g;
#ifdef MINIXST
	int sw, sh;
#endif

	if (TGET(&tsave) < 0)
		return -1;
	tsaved = 1;
	t = tsave;
	t.c_iflag &= ~(ICRNL | IXON | IXOFF | ISTRIP | INLCR | IGNCR);
	t.c_oflag &= ~OPOST;
	t.c_lflag &= ~(ICANON | ECHO | ISIG);
#ifdef MINIXST
	t.c_lflag &= ~IEXTEN;		/* no ^V, ^R ... of the terminal's own */
#endif
	t.c_cflag = (t.c_cflag & ~(CSIZE | PARENB)) | CS8;
#ifndef MINIXST			/* gcc's c_cc is 4 bytes off there; rd() asks first */
	t.c_cc[VMIN] = 0;
	t.c_cc[VTIME] = 0;
#endif
	TSET(&t);
	/* MGR's screen: hostname, width, height, border ... */
	if (ask(7, v, 3) < 0) {
		TSET(&tsave);
		tsaved = 0;
		fprintf(stderr, "archaic: no answer from MGR: run it in an MGR window\n");
		return -1;
	}
	bdr = v[2];
#ifdef MINIXST
	sw = v[0];
	sh = v[1];
#endif
	sprintf(nb, "\033%dP", PUSH);
	ostr(nb);
	opened = 1;
	signal(SIGTERM, bye);
	setup();
	if (coords(v) < 0) {
		g_close();
		return -1;
	}
	/* =WxH+X+Y: reshape the window (the inside is W x H) */
	gx = v[0];
	gy = v[1];
	gw = v[2];
	gh = v[3];
	g = geom;
#ifdef MINIXST
	if (!g || !*g) {	/* the screen is small: take all of it */
		gx = gy = 0;
		gw = sw - 2 * bdr;
		gh = sh - 2 * bdr;
		f = 1;
	}
#endif
	if (g && *g == '=')
		++g;
	if (g && *g >= '0' && *g <= '9') {
		g = num(g, &gw);
		if (*g == 'x' || *g == 'X') {
			g = num(g + 1, &gh);
			f = 1;
		}
	}
	if (g && (*g == '+' || *g == '-')) {
		neg = *g == '-';
		g = num(g + 1, &gx);
		if (neg)
			gx = -gx;
		if (*g == '+' || *g == '-') {
			neg = *g == '-';
			g = num(g + 1, &gy);
			if (neg)
				gy = -gy;
		}
		f = 1;
	}
	if (f) {
		if (gw < 200)
			gw = 200;
		if (gh < 100)
			gh = 100;
		sprintf(nb, "\033%d,%d,%d,%dW", gx, gy, gw + 2 * bdr,
			gh + 2 * bdr);
		ostr(nb);
		if (coords(v) < 0) {
			g_close();
			return -1;
		}
	}
	if (newscr(v[2], v[3]) < 0) {
		g_close();
		return -1;
	}
	g_flush();
	*w = ww;
	*h = wh;
	return 0;
}

void g_close()
{
	if (opened) {
		/* no events, the block cursor, then MGR's window as it was */
		ostr("\0331e\033-1e\0332e\033-2e\0335e\0336e\0330h\033p");
		oflush();
		opened = 0;
	}
	if (tsaved)
		TSET(&tsave);
	tsaved = 0;
}

/* one event from ib: 1 if e has it, 0 if ib has none (or only a part
 * of one: end 1 takes a lone Esc as a key) */
static int parse(e, end)
Event *e;
int end;
{
	static int v[8];
	int i, c;

	while (il > 0) {
		c = ib[0];
		if (c == 001) {			/* an event Archaic asked for */
			for (i = 1; i < il && ib[i] != '\n'; ++i)
				;
			if (i >= il) {
				if (il >= (int)sizeof ib)
					il = 0;		/* too long: not ours */
				return 0;
			}
			c = il > 1 ? ib[1] : 0;
			v[0] = v[1] = 0;
			nums(ib + 2, ib + i, v, 2);
			eat(i + 1);
			switch (c) {
			case 'd':
			case 'u':
			case 'm':
			case 'v':
				e->type = c == 'd' || c == 'm' ? E_DOWN : E_UP;
				e->key = c == 'd' || c == 'u' ? 1 : 3;
				e->x = v[0] - bdr;
				e->y = v[1] - bdr;
				return 1;
			case 's':		/* a new size */
				if (coords(v) < 0 || newscr(v[2], v[3]) < 0)
					break;
				e->type = E_SIZE;
				e->w = ww;
				e->h = wh;
				return 1;
			case 'r':		/* draw it all again */
				all();
				curop = -1;
				g_flush();
				break;
			}
			continue;
		}
		if (c == 033) {
			if (il < 2 || ib[1] == '[' && il < 3) {
				if (!end)
					return 0;
				eat(1);
				e->type = E_KEY;
				e->key = 033;
				return 1;
			}
			if (ib[1] != '[') {
				eat(1);
				e->type = E_KEY;
				e->key = 033;
				return 1;
			}
			c = ib[2];
#ifdef MINIXST
			if (c >= '0' && c <= '9') {	/* a function key: ESC [ n ~ */
				for (i = 3; i < il && ib[i] >= '0' && ib[i] <= '9'; ++i)
					;
				if (i >= il && !end)
					return 0;
				eat(i < il ? i + 1 : i);
				continue;
			}
			if (c == 'J')		/* Shift and Clr Home */
				c = 'F';
#endif
			eat(3);
			e->type = E_SCROLL;
			switch (c) {
			case 'A':
				e->key = S_STEP;
				e->y = -1;
				return 1;
			case 'B':
				e->key = S_STEP;
				e->y = 1;
				return 1;
			case 'I':
			case 'V':
				e->key = S_PAGE;
				e->y = -1;
				return 1;
			case 'G':
			case 'U':
				e->key = S_PAGE;
				e->y = 1;
				return 1;
			case 'H':
				e->key = S_TO;
				e->y = 0;
				return 1;
			case 'F':
				e->key = S_TO;
				e->y = 0x7fff;
				return 1;
			}
			continue;		/* a key Archaic does not use */
		}
		eat(1);
		e->type = E_KEY;
		e->key = c;
		return 1;
	}
	return 0;
}

/* wait 0: don't wait, 1: wait for an event, 2: wait at most 1/10 s */
int g_event(e, wait)
Event *e;
int wait;
{
	long t0 = g_ms(), left;

	for (;;) {
		if (parse(e, 0))
			return 1;
		if (il > 0 && g_ms() - tin >= 100L && parse(e, 1))
			return 1;
		if (wait == 0) {
			if (rd(0L) > 0)
				continue;
			return il > 0 && g_ms() - tin >= 100L ? parse(e, 1) : 0;
		}
		left = wait == 2 ? 100L - (g_ms() - t0) : -1L;
		if (wait == 2 && left <= 0)
			return 0;
		if (il > 0 && (left < 0 || left > 100L))
			left = 100L;	/* a part of a key: its rest, or Esc */
		rd(left);
	}
}
