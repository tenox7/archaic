/* cgi.c - Archaic's display for SCO CGI on SCO XENIX 386: the console's
 * screen in graphics, through CGI's driver for the card (CGIDISP: vga16
 * by default, 640 x 480 in 16 colors; CGIPATH /usr/lib/cgi).
 * Run it on the console: archaic [url].
 * - Archaic draws into fb.c's screen in memory. g_flush sends the part
 *   that changed with vb_pixels: a byte (a pen) for each pixel.
 * - CGI's device units count up from the bottom of the screen (v_opnwk
 *   mode 2): a picture's first row is its bottom one, at its origin.
 * - Colors: 16 colors are the VGA's (CGA's) 16, set with vs_color; 256
 *   (vga256) the 216 web colors; 2 black and white. Each pixel gets the
 *   nearest pen, from a table of 4096 colors (4 bits of red, green, blue).
 * - A scroll moves the pixels on the screen with vcp_bitmap (this file's
 *   g_copy: fb.c's is left out with FB_OWNCOPY).
 * - Keys: Archaic reads the console itself, raw, as mgr.c does: the
 *   arrows, Page Up, Page Down, Home and End come as ESC [ A ... Esc
 *   alone is a key once nothing has followed it for 1/10 s.
 * - The mouse: CGI's own input needs XENIX's event driver (/dev/event,
 *   from mkdev mouse). So Archaic reads the serial mouse itself:
 *   Microsoft's protocol, 1200 baud, 7 bits, on CGIMOUSE (/dev/tty2a by
 *   default), and Logitech's fourth byte for the middle button. The
 *   pointer is CGI's arrow (vsg_cursor 1, v_dspcur), taken away while
 *   Archaic draws.
 */
#include "fb.h"
#include <fcntl.h>
#include <termio.h>
#include <signal.h>
#include <sys/types.h>
#include <sys/select.h>		/* XENIX: struct timeval */
#include <sys/timeb.h>

#ifdef NOPROTO
char *malloc(), *getenv();
void free();
#else
#include <stdlib.h>
#endif

/* SCO CGI (libccgi): pens and places are 16 bits */
short v_opnwk(), v_clswk(), vq_error(), vs_defer(), vswr_mode();
short vb_pixels(), vcp_bitmap(), vqd_bitmap(), vs_color();
short vsg_cursor(), v_dspcur(), v_rmcur();

#define BAND 64000L		/* bytes in one vb_pixels, at most */
#define NQ 16			/* mouse events not given yet */
#define LV2 667			/* the CGA's levels, of 1000 */
#define LV1 333

int g_bar = 1;

static short wi[20], wo[66];	/* v_opnwk's in and out */
static short dh;		/* the workstation */
static short sbm;		/* the screen's bitmap */
static int opened;
static int sw, sh;		/* the screen */
static int npen;		/* pens Archaic uses: 2, 16 or 216 */
static int pr[256], pg[256], pb[256];	/* their colors, 0 to 255 */
static unsigned char nearp[4096];	/* 0xRGB (4 bits each): its pen */
static char *rows;		/* pens for vb_pixels */
static struct termio tsave, msave;
static int tsaved, msaved;
static int mf = -1;		/* the mouse */
static int mx, my;		/* the pointer */
static int mbut;		/* buttons down: 1 left, 2 middle, 4 right */
static int cur;			/* CGI's cursor shows */
static unsigned char mp[3];	/* a mouse packet */
static int mn;			/* its bytes so far; 3: a fourth may come */
static Event q[NQ];		/* from the mouse */
static int nq, iq;
static unsigned char ib[256];	/* keys */
static int il;
static long tin;		/* g_ms() when keys last came */

/* the CGA's 16 colors, of 1000 */
static short cga[16][3] = {
	0, 0, 0,	0, 0, LV2,	0, LV2, 0,	0, LV2, LV2,
	LV2, 0, 0,	LV2, 0, LV2,	LV2, LV1, 0,	LV2, LV2, LV2,
	LV1, LV1, LV1,	LV1, LV1, 1000,	LV1, 1000, LV1,	LV1, 1000, 1000,
	1000, LV1, LV1,	1000, LV1, 1000,	1000, 1000, LV1,	1000, 1000, 1000
};

void g_sbar(pos, max, vis)
long pos, max, vis;
{
}

/* the console has no titles */
void g_title(s)
char *s;
{
}

long g_colors()
{
	return npen >= 216 ? 256L : (long)npen;
}

long g_ms()
{
	static struct timeb tb;
	static long t0 = -1;

	ftime(&tb);
	if (t0 < 0)
		t0 = (long)tb.time;
	return ((long)tb.time - t0) * 1000L + tb.millitm;
}

int g_fd()
{
	return opened ? 0 : -1;
}

/* pen k is r, g, b (0 to 255) */
static void pen(k, r, g, b)
int k, r, g, b;
{
	static short in[3], out[3];

	in[0] = (short)(r * 1000L / 255);
	in[1] = (short)(g * 1000L / 255);
	in[2] = (short)(b * 1000L / 255);
	vs_color(dh, (short)k, in, out);
	pr[k] = r;
	pg[k] = g;
	pb[k] = b;
}

/* the pens, and each color's nearest one */
static void pens(ncol)
int ncol;
{
	long d, best;
	int i, k, r, g, b;

	if (ncol >= 256) {
		npen = 216;
		for (k = 0; k < 216; ++k)
			pen(k, k / 36 * 51, k / 6 % 6 * 51, k % 6 * 51);
	} else if (ncol >= 16) {
		npen = 16;
		for (k = 0; k < 16; ++k)
			pen(k, (int)(cga[k][0] * 255L / 1000),
				(int)(cga[k][1] * 255L / 1000),
				(int)(cga[k][2] * 255L / 1000));
	} else {
		npen = 2;
		pen(0, 0, 0, 0);
		pen(1, 255, 255, 255);
	}
	for (i = 0; i < 4096; ++i) {
		r = (i >> 8) * 17;
		g = (i >> 4 & 15) * 17;
		b = (i & 15) * 17;
		best = 0x7fffffffL;
		for (k = 0; k < npen; ++k) {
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

/* CGI's cursor: off while Archaic draws */
static void curoff()
{
	if (cur)
		v_rmcur(dh);
	cur = 0;
}

static void curon()
{
	if (mf < 0 || cur)
		return;
	v_dspcur(dh, (short)mx, (short)(sh - 1 - my));
	cur = 1;
}

/* rows y0 up to y1 - 1, x0 up to x1 - 1 of fb to the screen */
static void send(x0, y0, x1, y1)
int x0, y0, x1, y1;
{
	static short o[2], vw[2], vh[2];
	unsigned int *p, v;
	char *d;
	int w = x1 - x0, n, i, j, yb;

	n = (int)(BAND / w);
	if (n < 1)
		n = 1;
	for (yb = y1; yb > y0; yb -= n) {	/* from the bottom up */
		if (yb - y0 < n)
			n = yb - y0;
		d = rows;
		for (j = 1; j <= n; ++j) {	/* the band's bottom row first */
			p = fb + (long)(yb - j) * fbw + x0;
			for (i = 0; i < w; ++i) {
				v = p[i];
				*d++ = nearp[(v >> 12 & 0xf00) | (v >> 8 & 0xf0) |
					(v >> 4 & 0xf)];
			}
		}
		o[0] = x0;
		o[1] = sh - yb;
		vw[0] = 0;
		vw[1] = w - 1;
		vh[0] = 0;
		vh[1] = n - 1;
		vb_pixels(dh, o, (short)w, (short)n, vw, vh, rows);
	}
}

void g_flush()
{
	if (opened && fbx0 < fbx1 && fby0 < fby1) {
		curoff();
		send(fbx0, fby0, fbx1, fby1);
		curon();
	}
	fb_done();
}

/* x, y, w, h moved dy rows down (up if dy < 0): in fb, and on the
 * screen with vcp_bitmap */
int g_copy(x, y, w, h, dy)
int x, y, w, h, dy;
{
	static short s[4], d[2];
	unsigned int *sp, *dp;
	int a = y, b = y + h, i, j, n, x1 = x + w;

	if (a < 0)
		a = 0;
	if (a + dy < 0)
		a = -dy;
	if (b > fbh)
		b = fbh;
	if (b + dy > fbh)
		b = fbh - dy;
	if (x < 0)
		x = 0;
	if (x1 > fbw)
		x1 = fbw;
	n = x1 - x;
	if (dy == 0 || b <= a || n <= 0)
		return 1;
	g_flush();			/* the screen as fb first */
	for (j = 0; j < b - a; ++j) {	/* down: the last row first */
		sp = fb + (long)(dy > 0 ? b - 1 - j : a + j) * fbw + x;
		dp = sp + (long)dy * fbw;
		for (i = 0; i < n; ++i)
			dp[i] = sp[i];
	}
	if (!opened)
		return 1;
	s[0] = x;			/* left, bottom, right, top */
	s[1] = sh - b;
	s[2] = x1 - 1;
	s[3] = sh - 1 - a;
	d[0] = x;			/* the bottom left it goes to */
	d[1] = sh - b - dy;
	curoff();
	vcp_bitmap(dh, sbm, s, d);
	curon();
	return 1;
}

static void bye(sig)
int sig;
{
	g_close();
	exit(1);
}

int g_open(geom, w, h)
char *geom;
int *w, *h;
{
	static char dev[] = "CGIDISP ";	/* the variable that names it */
	static struct termio t;
	static short ext[4];
	char *m;
	int i;

	if (!isatty(0) || !isatty(1)) {
		fprintf(stderr, "archaic: run it on the console\n");
		return -1;
	}
	/* the console's modes before CGI's: v_opnwk makes it raw, and
	 * v_clswk sets back what it found */
	if (ioctl(0, TCGETA, &tsave) >= 0)
		tsaved = 1;
	if (!getenv("CGIPATH"))
		putenv("CGIPATH=/usr/lib/cgi");
	if (!getenv("CGIDISP"))
		putenv("CGIDISP=vga16");
	wi[0] = 2;			/* device units: pixels */
	for (i = 1; i <= 10; ++i)
		wi[i] = 1;
	for (i = 0; i < 8; ++i)
		wi[11 + i] = dev[i];
	if (v_opnwk(wi, &dh, wo) < 0) {
		fprintf(stderr, "archaic: CGI: no screen (CGIDISP %s, error %d)\n",
			getenv("CGIDISP"), vq_error());
		tsaved = 0;
		return -1;
	}
	opened = 1;
	signal(SIGTERM, bye);
	signal(SIGHUP, bye);
	signal(SIGINT, bye);
	signal(SIGQUIT, bye);
	vs_defer(dh, 2);		/* ASAP */
	sw = wo[0] + 1;
	sh = wo[1] + 1;
	sbm = 0;
	vqd_bitmap(dh, &sbm, ext);
	vswr_mode(dh, 4);		/* replace */
	pens((int)wo[13]);
	rows = malloc((unsigned)BAND + sw);
	if (!rows || fb_size(sw, sh) < 0) {
		g_close();
		fprintf(stderr, "archaic: no memory\n");
		return -1;
	}
	/* the keys: raw */
	if (tsaved) {
		t = tsave;
		t.c_iflag &= ~(ICRNL | IXON | IXOFF | ISTRIP | INLCR | IGNCR);
		t.c_lflag &= ~(ICANON | ECHO | ISIG);
		t.c_cc[VMIN] = 0;
		t.c_cc[VTIME] = 0;
		ioctl(0, TCSETAW, &t);
	}
	/* the mouse: its name for a new mouse (M3 ...) goes first */
	m = getenv("CGIMOUSE");
	mf = open(m ? m : "/dev/tty2a", O_RDWR | O_NDELAY);
	if (mf >= 0 && ioctl(mf, TCGETA, &msave) >= 0) {
		msaved = 1;
		t = msave;
		t.c_iflag = 0;
		t.c_oflag = 0;
		t.c_lflag = 0;
		t.c_cflag = B1200 | CS7 | CREAD | CLOCAL;
		t.c_cc[VMIN] = 0;
		t.c_cc[VTIME] = 0;
		ioctl(mf, TCSETAW, &t);
		nap(500L);
		ioctl(mf, TCFLSH, 0);
	}
	mx = sw / 2;
	my = sh / 2;
	vsg_cursor(dh, 1);		/* the arrow */
	*w = sw;
	*h = sh;
	g_flush();
	return 0;
}

void g_close()
{
	if (opened) {
		curoff();
		v_clswk(dh);
		opened = 0;
	}
	if (tsaved)
		ioctl(0, TCSETAW, &tsave);
	tsaved = 0;
	if (mf >= 0) {
		if (msaved)
			ioctl(mf, TCSETAW, &msave);
		close(mf);
	}
	msaved = 0;
	mf = -1;
}

static void push(type, key)
int type, key;
{
	if (nq >= NQ)
		return;
	q[nq].type = type;
	q[nq].key = key;
	q[nq].x = mx;
	q[nq].y = my;
	q[nq].w = q[nq].h = 0;
	++nq;
}

/* buttons now b: an event for each change */
static void buttons(b)
int b;
{
	static int key[3] = { 1, 2, 3 };
	int i, m;

	for (i = 0; i < 3; ++i) {
		m = 1 << i;
		if ((b & m) != (mbut & m))
			push(b & m ? E_DOWN : E_UP, key[i]);
	}
	mbut = b;
}

/* bytes from the mouse: Microsoft's packets of 3 bytes (the first has
 * 0x40), and a fourth for the middle button (0x20) */
static void mouse(s, n)
unsigned char *s;
int n;
{
	int c, dx, dy, x, y;

	if (iq >= nq)
		iq = nq = 0;
	for (; n > 0; --n) {
		c = *s++ & 0x7f;
		if (c & 0x40) {
			mp[0] = c;
			mn = 1;
			continue;
		}
		if (mn == 3) {			/* the middle button */
			buttons(c & 0x20 ? mbut | 2 : mbut & ~2);
			mn = 0;
			continue;
		}
		if (mn < 1)
			continue;
		mp[mn++] = c;
		if (mn < 3)
			continue;
		dx = (mp[0] & 3) << 6 | mp[1] & 0x3f;
		dy = (mp[0] & 0xc) << 4 | mp[2] & 0x3f;
		if (dx >= 128)
			dx -= 256;
		if (dy >= 128)
			dy -= 256;
		x = mx + dx;
		y = my + dy;
		if (x < 0)
			x = 0;
		if (x >= sw)
			x = sw - 1;
		if (y < 0)
			y = 0;
		if (y >= sh)
			y = sh - 1;
		if (x != mx || y != my) {
			mx = x;
			my = y;
			if (cur) {
				curoff();
				curon();
			}
			if (mbut)
				push(E_MOVE, 0);
		}
		buttons((mp[0] & 0x20 ? 1 : 0) | (mbut & 2) |
			(mp[0] & 0x10 ? 4 : 0));
	}
}

/* wait at most ms (-1: as long as it takes) for keys or the mouse, and
 * read them. The number of bytes read, 0 for none */
static int rd(ms)
long ms;
{
	static struct timeval tv;
	static unsigned char mb[64];
	fd_set r;
	int n, got = 0;

	FD_ZERO(&r);
	FD_SET(0, &r);
	if (mf >= 0)
		FD_SET(mf, &r);
	tv.tv_sec = ms < 0 ? 0 : ms / 1000;
	tv.tv_usec = ms < 0 ? 0 : ms % 1000 * 1000L;
	if (select((mf > 0 ? mf : 0) + 1, &r, (fd_set *)0, (fd_set *)0,
		ms < 0 ? (struct timeval *)0 : &tv) <= 0)
		return 0;
	if (FD_ISSET(0, &r) && il < (int)sizeof ib) {
		n = read(0, (char *)ib + il, (int)sizeof ib - il);
		if (n > 0) {
			il += n;
			tin = g_ms();
			got += n;
		}
	}
	if (mf >= 0 && FD_ISSET(mf, &r)) {
		n = read(mf, (char *)mb, (int)sizeof mb);
		if (n > 0) {
			mouse(mb, n);
			got += n;
		}
	}
	return got;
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

/* one key from ib: 1 if e has it, 0 if ib has none (or only a part of
 * one: end 1 takes a lone Esc as a key) */
static int keys(e, end)
Event *e;
int end;
{
	int c;

	while (il > 0) {
		c = ib[0];
		if (c != 033) {
			eat(1);
			e->type = E_KEY;
			e->key = c;
			return 1;
		}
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
		/* a key Archaic does not use */
	}
	return 0;
}

/* a mouse event, if one waits */
static int pop(e)
Event *e;
{
	if (iq >= nq)
		return 0;
	e->type = q[iq].type;
	e->key = q[iq].key;
	e->x = q[iq].x;
	e->y = q[iq].y;
	e->w = e->h = 0;
	++iq;
	return 1;
}

/* wait 0: don't wait, 1: wait for an event, 2: wait at most 1/10 s */
int g_event(e, wait)
Event *e;
int wait;
{
	long t0 = g_ms(), left;

	for (;;) {
		if (pop(e) || keys(e, 0))
			return 1;
		if (il > 0 && g_ms() - tin >= 100L && keys(e, 1))
			return 1;
		if (wait == 0) {
			if (rd(0L) > 0)
				continue;
			return il > 0 && g_ms() - tin >= 100L ? keys(e, 1) : 0;
		}
		left = wait == 2 ? 100L - (g_ms() - t0) : -1L;
		if (wait == 2 && left <= 0)
			return 0;
		if (il > 0 && (left < 0 || left > 100L))
			left = 100L;	/* a part of a key: its rest, or Esc */
		rd(left);
	}
}
