/* plan9.c - Archaic's display for Plan 9 (9front): the rio window that
 * Archaic runs in, drawn with libdraw. It shows fb.c's screen in memory:
 * g_flush loads the rows that changed into an image of 32-bit pixels
 * (XRGB32, the same bytes as fb's 0xRRGGBB on a little-endian CPU) and
 * draws them on the window. The colors: as many as the screen shows
 * (16 bits and more: millions).
 *
 * Built with APE (pcc), as the core and nsock.c: APE has libdraw and the
 * event library too. Their Image and Event are not Archaic's: they are
 * renamed here (DImage, DEvent).
 *
 * Mouse: the left, middle and right buttons, the wheel (buttons 4 and 5)
 * scrolls a quarter of the window. Keys: Return comes as '\n' (Archaic
 * wants '\r'), the up and down arrows scroll a quarter of the window,
 * Page Up and Page Down a window. rio has no scroll bar for a program:
 * Archaic draws its own (g_bar). The window's title goes to /dev/label.
 * A geometry (=WxH+X+Y) resizes and moves the window through /dev/wctl
 * (rio resizes only the current window: Archaic makes it current).
 * The window is closed with rio's Delete: the program then gets a
 * hangup note and ends. No file to wait on: g_fd() is -1.
 */
#define _PLAN9_SOURCE
#define Image DImage
#define Event DEvent
#include <u.h>
#include <draw.h>
#include <event.h>
#include <keyboard.h>
#undef Image
#undef Event
#include "fb.h"
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/time.h>

static DImage *img;		/* fb's pixels on the display: fbw x fbh */
static int resized;		/* eresized was called */
static int obut;		/* the buttons that were down */
static int ox, oy;		/* where the mouse was */
static Mouse pend;		/* a mouse event with more changes to give */
static int npend;
static int tkey;		/* the timer's event key (wait 2) */

int g_bar = 1;

void g_sbar(pos, max, vis)
long pos, max, vis;
{
}

static int mkimg()
{
	if (img)
		freeimage(img);
	img = allocimage(display, Rect(0, 0, fbw, fbh), XRGB32, 0, DWhite);
	return img ? 0 : -1;
}

/* libdraw calls it when rio moved, uncovered or resized the window */
void eresized(new)
int new;
{
	if (new && getwindow(display, Refnone) < 0) {
		fprintf(stderr, "archaic: can't reattach to window\n");
		exit(1);
	}
	resized = 1;
}

/* rio's window: resize and move it as fb_geom's f says (the sizes count
 * rio's border). rio resizes only the current window: make it current
 * first. */
static void wctl(f, w, h, x, y)
int f, w, h, x, y;
{
	char s[100];
	Rectangle r;
	int fd;

	if (!(f & 3) || (fd = open("/dev/wctl", O_WRONLY)) < 0)
		return;
	write(fd, "current", 7);
	r = screen->r;
	w = f & 1 ? w + 2 * Borderwidth : Dx(r) + 2 * Borderwidth;
	h = f & 1 ? h + 2 * Borderwidth : Dy(r) + 2 * Borderwidth;
	if (f & 2) {		/* X, Y from the right or the bottom */
		r = display->image->r;
		if (f & 4)
			x = r.max.x - w - x;
		if (f & 8)
			y = r.max.y - h - y;
		sprintf(s, "resize -r %d %d %d %d", x, y, x + w, y + h);
	} else
		sprintf(s, "resize -dx %d -dy %d", w, h);
	write(fd, s, strlen(s));
	close(fd);
}

int g_open(geom, w, h)
char *geom;
int *w, *h;
{
	int gw = 800, gh = 600, x = 0, y = 0, f;

	if (initdraw(nil, nil, "archaic") < 0)
		return -1;
	f = fb_geom(geom, &gw, &gh, &x, &y);
	if (gw < 200)
		gw = 200;
	if (gh < 100)
		gh = 100;
	wctl(f, gw, gh, x, y);
	einit(Emouse | Ekeyboard);
	if (f & 3)
		eresized(1);
	resized = 0;
	gw = Dx(screen->r);
	gh = Dy(screen->r);
	if (fb_size(gw, gh) < 0 || mkimg() < 0)
		return -1;
	*w = gw;
	*h = gh;
	return 0;
}

/* the screen's colors: 2 to its depth, millions from 16 bits on */
long g_colors()
{
	int d = screen ? screen->depth : 24;

	return d >= 15 ? 1L << 24 : d < 2 ? 2L : 1L << d;
}

void g_close()
{
	if (img)
		freeimage(img);
	img = 0;
	closedisplay(display);
}

/* the title is ISO 8859-1, rio's label UTF-8 */
void g_title(s)
char *s;
{
	static char t[400];
	int c, n = 0, fd;

	for (; *s && n < (int)sizeof t - 3; ++s) {
		c = *s & 0377;
		if (c < 0200)
			t[n++] = c;
		else {
			t[n++] = 0300 | c >> 6;
			t[n++] = 0200 | (c & 077);
		}
	}
	if ((fd = open("/dev/label", O_WRONLY | O_TRUNC)) >= 0) {
		write(fd, t, n);
		close(fd);
	}
}

void g_flush()
{
	Rectangle r;

	if (fbx0 < fbx1) {
		/* whole rows: fb's rows are next to each other */
		r = Rect(0, fby0, fbw, fby1);
		loadimage(img, r, (uchar *)(fb + (long)fby0 * fbw),
			(fby1 - fby0) * fbw * 4);
		r = Rect(fbx0, fby0, fbx1, fby1);
		draw(screen, rectaddpt(r, screen->r.min), img, nil, r.min);
		fb_done();
	}
	flushimage(display, 1);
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
	return (long)((tv.tv_sec * 1000L + tv.tv_usec / 1000) & 0x3fffffffL);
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

static int kbd(e, r)
Event *e;
int r;
{
	switch (r) {
	case '\n':
		return key(e, '\r');
	case Kup:
		return scrl(e, -1, S_STEP);
	case Kdown:
		return scrl(e, 1, S_STEP);
	case Kpgup:
		return scrl(e, -1, S_PAGE);
	case Kpgdown:
		return scrl(e, 1, S_PAGE);
	}
	if (r > 0 && r < 0400)
		return key(e, r);
	return 0;
}

/* a mouse event: one change of a button at a time (the rest waits in
 * pend), or a move with a button down */
static int mouse(e, m)
Event *e;
Mouse *m;
{
	int x = m->xy.x - screen->r.min.x, y = m->xy.y - screen->r.min.y;
	int b = m->buttons, ch = (b ^ obut) & 037, i;

	npend = 0;
	if (ch) {
		for (i = 0; !(ch & 1 << i); ++i)
			;
		obut ^= 1 << i;
		if (obut != b) {	/* more changes */
			pend = *m;
			npend = 1;
		}
		ox = x;
		oy = y;
		if (i >= 3) {		/* the wheel: on its press */
			if (b & 1 << i)
				return scrl(e, i == 3 ? -1 : 1, S_STEP);
			return 0;
		}
		e->type = b & 1 << i ? E_DOWN : E_UP;
		e->x = x;
		e->y = y;
		e->key = i + 1;
		return 1;
	}
	if ((b & 7) && (x != ox || y != oy)) {
		ox = x;
		oy = y;
		e->type = E_MOVE;
		e->x = x;
		e->y = y;
		e->key = 0;
		return 1;
	}
	return 0;
}

/* the window was resized (E_SIZE), or moved or uncovered (drawn again) */
static int newwin(e)
Event *e;
{
	int w = Dx(screen->r), h = Dy(screen->r);

	resized = 0;
	if (w != fbw || h != fbh) {
		if (fb_size(w, h) < 0 || mkimg() < 0) {
			e->type = E_QUIT;
			return 1;
		}
		e->type = E_SIZE;
		e->w = w;
		e->h = h;
		return 1;
	}
	draw(screen, screen->r, img, nil, ZP);
	flushimage(display, 1);
	return 0;
}

int g_event(e, wait)
Event *e;
int wait;
{
	DEvent ev;
	ulong k;

	for (;;) {
		if (resized && newwin(e))
			return 1;
		if (npend) {
			if (mouse(e, &pend))
				return 1;
			continue;
		}
		if (!wait && !ecanmouse() && !ecankbd())
			return 0;
		if (wait == 2) {
			if (!tkey)
				tkey = etimer(0, 100);
			k = eread(Emouse | Ekeyboard | tkey, &ev);
		} else
			k = eread(Emouse | Ekeyboard, &ev);
		if (resized && newwin(e))
			return 1;
		if (k == Ekeyboard) {
			if (kbd(e, (int)ev.kbdc))
				return 1;
		} else if (k == Emouse) {
			if (mouse(e, &ev.mouse))
				return 1;
		} else if (k == tkey)
			return 0;
	}
}
