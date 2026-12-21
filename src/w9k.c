/* w9k.c - Archaic's display for HP Windows/9000 (HP-UX 7 on the HP 9000
 * Series 300): a graphics window of the window manager, drawn with
 * Starbase. It shows fb.c's screen in memory: g_flush writes the rows
 * that changed as bytes, a color number for each pixel (dcblock_write).
 *
 * The colors: on a screen of 256 colors (the 98550) the 216 web colors
 * go into cells 16 to 231 of the color map (define_color_table), and
 * each pixel gets the nearest of them. On a screen of 16 colors (the
 * 98543) or black and white (the 98544) the pictures come in 1 bit.
 *
 * The window is retained (the window manager keeps its pixels when it
 * is covered). Input comes as packets (wgskbd mode 2, winput_read):
 * keys, the mouse buttons, the mouse moves (K_TRACK), a new size, a
 * repaint, the window's Destroy. Prev and Next scroll a window, the up
 * and down arrows a quarter of it. Archaic draws its own scroll bar.
 * The window has no file to wait on: g_fd() is -1.
 *
 * Run it in a window of Windows/9000 (wmstart): $WMDIR names the window
 * manager's folder. mkhpux7 builds it as archaic9000.
 */
#include "fb.h"
#include <sys/types.h>
#include <sys/time.h>
#include <fcntl.h>
#include <window.h>
#include <starbase.c.h>

#ifdef NOPROTO
char *getenv();
char *malloc();
#endif

#define NOMASK ((fd_set *)0)

static int wmfd = -1, gfd = -1;
static int ncol;			/* the color map's cells */
static int obut;			/* the buttons that are down */
static unsigned char *row;		/* a band of g_flush's color numbers */
static int rowh;			/* its rows */
static struct event_code ev[25];	/* winput_read's packets */
static int nev, iev;
static char wname[WINNAMEMAX + 8];

#define BAND 16				/* g_flush's rows at a time */

int g_bar = 1;

void g_sbar(pos, max, vis)
long pos, max, vis;
{
}

/* the web colors (6 x 6 x 6) in cells 16 to 231 */
static void cube()
{
	static float c[216][3];
	int r, g, b, i = 0;

	for (r = 0; r < 6; ++r)
		for (g = 0; g < 6; ++g)
			for (b = 0; b < 6; ++b) {
				c[i][0] = r / 5.0;
				c[i][1] = g / 5.0;
				c[i][2] = b / 5.0;
				++i;
			}
	define_color_table(gfd, 16, 216, c);
}

static int band(w)
int w;
{
	if (row)
		free((char *)row);
	row = (unsigned char *)malloc((unsigned)(w * BAND));
	rowh = row ? BAND : 0;
	return row ? 0 : -1;
}

int g_open(geom, w, h)
char *geom;
int *w, *h;
{
	static char path[WINNAMEMAX + 8], driver[100];
	int gw = 640, gh = 400, x = 40, y = 40, f, sw, sh, bpp, sfk, i;

	if (!getenv("WMDIR")) {
		fprintf(stderr, "archaic: run it in a Windows/9000 window (no WMDIR)\n");
		return -1;
	}
	wmpathmake("WMDIR", "wm", path);
	wmfd = open(path, O_RDWR);
	if (wmfd < 0 || winit(wmfd) < 0) {
		fprintf(stderr, "archaic: can't open the window manager %s\n", path);
		return -1;
	}
	if (wgetscreen(wmfd, &sw, &sh, &bpp, &ncol, &sfk) < 0) {
		sw = 1024;
		sh = 768;
		ncol = 2;
	}
	f = fb_geom(geom, &gw, &gh, &x, &y);
	if (f & 4)
		x = sw - gw - x;
	if (f & 8)
		y = sh - gh - y;
	if (gw < 200)
		gw = 200;
	if (gh < 100)
		gh = 100;
	if (gw > sw)
		gw = sw;
	if (gh > sh)
		gh = sh;
	/* the window's name: archaic, or archaic2 ... if one is there */
	for (i = 1; i < 10; ++i) {
		if (i == 1)
			sprintf(wname, "archaic");
		else
			sprintf(wname, "archaic%d", i);
		wmpathmake("WMDIR", wname, path);
		if (wcreate_graphics(wmfd, path, x, y, gw, gh, sw, sh,
			SETRETAIN, 1) == 0)	/* 1: a normal border */
			break;
	}
	if (i == 10) {
		fprintf(stderr, "archaic: can't make a window\n");
		return -1;
	}
	if (wminquire(wmfd, "WMDRIVER", driver) < 0 || !driver[0])
		sprintf(driver, "hp98550");
	gfd = gopen(path, OUTDEV, driver, INIT);
	if (gfd < 0) {
		fprintf(stderr, "archaic: gopen %s %s failed\n", path, driver);
		return -1;
	}
	winit(gfd);
	/* no clip: Starbase's default clips to a square in the middle of
	 * the window's raster (the virtual device's 0 to 1 on both sides),
	 * and dcblock_write lost the pixels outside it */
	clip_indicator(gfd, CLIP_OFF);
	wrecover(gfd, SETRECOVER);	/* so that autodestroy works */
	wautodestroy(gfd, SETAUTODESTROY);	/* gone at the last close */
	if (ncol >= 256)
		cube();
	wgskbd(gfd, 2);			/* packets: winput_read */
	winput_conf(gfd, K_TRACK, 1);	/* and the mouse moves */
	fcntl(gfd, F_SETFL, fcntl(gfd, F_GETFL, 0) | O_NDELAY);
	wtop(gfd, SETTOP);
	wselect(gfd, SETSELECT);
	if (fb_size(gw, gh) < 0 || band(gw) < 0)
		return -1;
	*w = gw;
	*h = gh;
	return 0;
}

long g_colors()
{
	return ncol >= 256 ? 256L : 2L;
}

void g_close()
{
	if (gfd >= 0)
		gclose(gfd);
	if (wmfd >= 0)
		close(wmfd);
	gfd = wmfd = -1;
}

void g_title(s)
char *s;
{
	static char t[128];
	int n;

	for (n = 0; s[n] && n < (int)sizeof t - 1; ++n)
		t[n] = s[n];
	t[n] = 0;
	wsetlabel(gfd, t);
}

/* the color number of 0xRRGGBB: the nearest web color, or black (0) and
 * white (1) on a screen with no colors */
static int cnum(p)
unsigned int p;
{
	static unsigned int lp = FB_WHITE + 1;
	static int li;
	int r, g, b;

	if (p == lp)
		return li;
	lp = p;
	r = (int)(p >> 16 & 255);
	g = (int)(p >> 8 & 255);
	b = (int)(p & 255);
	if (ncol < 256)
		li = r + g + b >= 384 ? 1 : 0;
	else
		li = 16 + (r * 5 + 127) / 255 * 36 + (g * 5 + 127) / 255 * 6 +
			(b * 5 + 127) / 255;
	return li;
}

void g_flush()
{
	unsigned int *s;
	unsigned char *d;
	int x0 = fbx0, w = fbx1 - fbx0, y, n, i, j;

	if (w > 0 && fby1 > fby0 && row) {
		for (y = fby0; y < fby1; y += n) {
			n = fby1 - y;
			if (n > rowh)
				n = rowh;
			for (j = 0; j < n; ++j) {
				s = fb + (long)(y + j) * fbw + x0;
				d = row + (long)j * w;
				for (i = 0; i < w; ++i)
					d[i] = (unsigned char)cnum(s[i]);
			}
			dcblock_write(gfd, x0, y, w, n, row, 0);
		}
		fb_done();
	}
	make_picture_current(gfd);
}

int g_fd()
{
	return -1;
}

/* a clock in milliseconds (for the spinner) */
long g_ms()
{
	struct timeval tv;

	gettimeofday(&tv, (struct timezone *)0);
	return (tv.tv_sec % 1000000L) * 1000L + tv.tv_usec / 1000;
}

/* wait ms milliseconds */
static void nap(ms)
int ms;
{
	struct timeval tv;

	tv.tv_sec = 0;
	tv.tv_usec = ms * 1000L;
	select(0, NOMASK, NOMASK, NOMASK, &tv);
}

static int scrl(e, y, unit)
Event *e;
int y, unit;
{
	e->type = E_SCROLL;
	e->x = 0;
	e->y = y;
	e->key = unit;
	return 1;
}

static int key(e, k)
Event *e;
int k;
{
	e->type = E_KEY;
	e->key = k;
	return 1;
}

/* a key: a letter (Ctrl turns @ to _ into 0 to 31), or a special key */
static int kbd(e, p)
Event *e;
struct event_code *p;
{
	int c = p->data_byte;

	if (p->control_byte & K_UP)
		return 0;
	if (!(p->control_byte & K_SPECIAL)) {
		if ((p->control_byte & K_CONTROL_B) && c >= '@' && c < 0177)
			c &= 037;
		return key(e, c);
	}
	switch (c) {
	case K_PREV:
		return scrl(e, -1, S_PAGE);
	case K_NEXT:
		return scrl(e, 1, S_PAGE);
	case K_UP_ARROW:
		return scrl(e, -1, S_STEP);
	case K_DOWN_ARROW:
		return scrl(e, 1, S_STEP);
	case K_RETURN:
	case K_ENTER:
	case K_NP_ENTER:
		return key(e, '\r');
	case K_BACKSPACE:
		return key(e, '\b');
	case K_TAB:
		return key(e, '\t');
	case K_DELETE_CHAR:
		return key(e, 0177);
	}
	return 0;
}

/* a button: 1 to 3 */
static int button(e, p, b)
Event *e;
struct event_code *p;
int b;
{
	if (b < 1 || b > 3)
		return 0;
	if (p->control_byte & K_UP) {
		obut &= ~(1 << b);
		e->type = E_UP;
	} else {
		obut |= 1 << b;
		e->type = E_DOWN;
	}
	e->x = p->x;
	e->y = p->y;
	e->key = b;
	return 1;
}

/* the window has a new size: E_SIZE */
static int newsize(e)
Event *e;
{
	int x, y, w, h, dx, dy, rw, rh;

	if (wgetcoords(gfd, &x, &y, &w, &h, &dx, &dy, &rw, &rh) < 0)
		return 0;
	if (w == fbw && h == fbh)
		return 0;
	if (fb_size(w, h) < 0 || band(w) < 0) {
		e->type = E_QUIT;
		return 1;
	}
	e->type = E_SIZE;
	e->w = w;
	e->h = h;
	return 1;
}

static int packet(e, p)
Event *e;
struct event_code *p;
{
	if (!(p->control_byte & K_EVENT)) {
		if ((p->control_byte & K_SPECIAL) && p->data_byte >= K_BUTTON1 &&
			p->data_byte <= K_BUTTON8)
			return button(e, p, p->data_byte - K_BUTTON1 + 1);
		return kbd(e, p);
	}
	switch (p->event_byte) {
	case K_BUTTON:
		return button(e, p, p->data_byte >= K_BUTTON1 ?
			p->data_byte - K_BUTTON1 + 1 : p->data_byte);
	case K_MOUSE_MOVE:
		if (!obut)
			return 0;
		/* only the last place of the moves that are here counts */
		while (iev < nev && (ev[iev].control_byte & K_EVENT) &&
			ev[iev].event_byte == K_MOUSE_MOVE)
			p = &ev[iev++];
		e->type = E_MOVE;
		e->x = p->x;
		e->y = p->y;
		e->key = 0;
		return 1;
	case K_SIZE_LR_CT:
		return newsize(e);
	case K_REPAINT:
	case K_ICON_EXP:
		fbx0 = fby0 = 0;
		fbx1 = fbw;
		fby1 = fbh;
		g_flush();
		return 0;
	case K_DESTROY:
		e->type = E_QUIT;
		return 1;
	}
	return 0;
}

int g_event(e, wait)
Event *e;
int wait;
{
	int t = 0;

	for (;;) {
		while (iev < nev)
			if (packet(e, &ev[iev++]))
				return 1;
		nev = winput_read(gfd, ev, 25);
		iev = 0;
		if (nev > 0)
			continue;
		nev = 0;
		if (!wait || (wait == 2 && t >= 100))
			return 0;
		nap(20);
		t += 20;
	}
}
