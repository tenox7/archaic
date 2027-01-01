/* w9k.c - Archaic's display for HP Windows/9000 (HP-UX 7 on the HP 9000
 * Series 300): a graphics window of the window manager, drawn with
 * Starbase. It shows fb.c's screen in memory: g_flush writes the rows
 * that changed as bytes, a color number for each pixel (dcblock_write).
 *
 * Use the existing system color table, shared by other windows. Map
 * RGB pixels to its nearest entries without changing any colors.
 *
 * The window is retained (the window manager keeps its pixels when it
 * is covered). Input comes as packets (wgskbd mode 2, winput_read):
 * keys, the mouse buttons, the mouse moves (K_TRACK), a new size, a
 * repaint, the window's Destroy. Prev and Next scroll a window, the up
 * and down arrows a quarter of it. Use native window scroll bars.
 * Wait on the native input descriptor, with a geometry watchdog.
 *
 * Run it in a window of Windows/9000 (wmstart): $WMDIR names the window
 * manager's folder. mkhpux7 builds it as archaic9000.
 */
#include "fb.h"
#include <sys/types.h>
#include <sys/time.h>
#include <fcntl.h>
#include <errno.h>
#include <window.h>
#include <starbase.c.h>

#ifdef NOPROTO
char *getenv();
char *malloc();
#endif

#define NOMASK ((fd_set *)0)

static int wmfd = -1, gfd = -1, wd = -1;
static int ncol, unique;	/* the color map's cells and distinct colors */
static int rgb[256][3];
/* a direct-mapped cache of RGB values and their palette indices */
static unsigned int tag[4096];
static unsigned char mapped[4096], valid[4096];
static int obut;			/* the buttons that are down */
static int dead;			/* the window manager destroyed the window */
static unsigned char row[65536];		/* a band of g_flush's color numbers */
static struct event_code ev[25];	/* winput_read's packets */
static int nev, iev;
static long geometry_checked;
static char wname[WINNAMEMAX + 8];

int g_bar = 0;

/* show the page's place in the window manager's vertical scrollbar */
void g_sbar(pos, max, vis)
long pos, max, vis;
{
	int size;

	if (gfd < 0)
		return;
	if (max <= 0) {
		wscroll_set(gfd, SCROLLBAR_V, SCROLLBAR_USERMODE);
		return;
	}
	/* The elevator occupies the visible fraction of the whole page. */
	size = (int)((double)vis * max / (max + vis));
	if (size < 1)
		size = 1;
	wscroll_set(gfd, SCROLLBAR_V, SCROLLBAR_USERMODE | SCROLLBAR_ARROWS |
		SCROLLBAR_ELEVATOR | SCROLLBAR_SCALE, (int)pos, 0, (int)max, size);
}

/* read the shared palette without changing the other windows' colors */
static void palette()
{
	int i, j, k, count;
	static float cmap[256][3];

	if (ncol < 2)
		ncol = 2;
	if (ncol > 256)
		ncol = 256;
	for (i = 0; i < 4096; ++i)
		valid[i] = 0;
	inquire_color_table(gfd, 0, ncol, cmap);
	unique = 0;
	for (i = 0; i < ncol; ++i) {
		for (k = 0; k < 3; ++k) {
			count = (int)(cmap[i][k] * 255.0 + 0.5);
			if (count < 0)
				count = 0;
			if (count > 255)
				count = 255;
			rgb[i][k] = count;
		}
		for (j = 0; j < i; ++j)
			if (rgb[i][0] == rgb[j][0] &&
			    rgb[i][1] == rgb[j][1] &&
			    rgb[i][2] == rgb[j][2])
				break;
		if (j == i)
			++unique;
	}
	/* fall back to black and white if the inquiry gave no usable colors */
	if (unique < 2) {
		ncol = unique = 2;
		rgb[0][0] = rgb[0][1] = rgb[0][2] = 0;
		rgb[1][0] = rgb[1][1] = rgb[1][2] = 255;
	}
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
		g_close();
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
		g_close();
		return -1;
	}
	if (wminquire(wmfd, "WMDRIVER", driver) < 0 || !driver[0])
		sprintf(driver, "hp98550");
	gfd = gopen(path, OUTDEV, driver, INIT);
	if (gfd < 0) {
		fprintf(stderr, "archaic: gopen %s %s failed\n", path, driver);
		g_close();
		return -1;
	}
	if (winit(gfd) < 0) {
		g_close();
		return -1;
	}
	/* map both axes to the full window raster */
	mapping_mode(gfd, TRUE);
	clip_indicator(gfd, CLIP_TO_RECT);
	wrecover(gfd, SETRECOVER);	/* so that autodestroy works */
	wautodestroy(gfd, SETAUTODESTROY);	/* gone at the last close */
	palette();
	/* Keep input packets and Starbase output on separate descriptors. */
	wd = open(path, O_RDWR | O_NDELAY);
	if (wd < 0 || winit(wd) < 0 || wgskbd(wd, 2) < 0) {
		g_close();
		return -1;
	}
	winput_conf(wd, K_TRACK, 0);
	wsetecho(gfd, 3, 0, 0, FALSE);
	wscroll_set(gfd, SCROLLBAR_H | SCROLLBAR_V, SCROLLBAR_USERMODE);
	wtop(gfd, SETTOP);
	wselect(gfd, SETSELECT);
	/* reserve the largest view once, if memory permits */
	fb_reserve((long)sw * sh);
	if (fb_size(gw, gh) < 0) {
		g_close();
		return -1;
	}
	geometry_checked = g_ms();
	*w = gw;
	*h = gh;
	return 0;
}

long g_colors()
{
	return unique > 2 ? (long)ncol : 2L;
}

void g_close()
{
	if (wd >= 0)
		close(wd);
	if (gfd >= 0) {
		if (!dead)
			wterminate(gfd);
		gclose(gfd);
	}
	if (wmfd >= 0)
		close(wmfd);
	wd = gfd = wmfd = -1;
}

void g_title(s)
char *s;
{
	static char t[128];
	int n;

	for (n = 0; s[n] && n < (int)sizeof t - 1; ++n)
		t[n] = s[n];
	t[n] = 0;
	if (gfd >= 0 && !dead)
		wsetlabel(gfd, t);
}

/* the closest existing color to 0xRRGGBB, cached by the full RGB value */
static int cnum(v)
unsigned int v;
{
	int h, i, r, g, b, dr, dg, db, best = 0;
	long dist, bd;

	h = ((v >> 12) ^ v ^ (v >> 6)) & 4095;
	if (valid[h] && tag[h] == v)
		return mapped[h];
	r = (v >> 16) & 255;
	g = (v >> 8) & 255;
	b = v & 255;
	bd = 0x7fffffffL;
	for (i = 0; i < ncol; ++i) {
		dr = r - rgb[i][0];
		dg = g - rgb[i][1];
		db = b - rgb[i][2];
		/* weight green and red more heavily than blue */
		dist = (long)dr * dr * 2 + (long)dg * dg * 4 + (long)db * db;
		if (dist < bd) {
			best = i;
			bd = dist;
			if (!dist)
				break;
		}
	}
	tag[h] = v;
	mapped[h] = best;
	valid[h] = 1;
	return best;
}

void g_flush()
{
	unsigned int *s;
	unsigned char *d;
	int x0 = fbx0, w = fbx1 - fbx0, y, n, i, j;

	if (gfd < 0 || dead)
		return;
	if (w > 0 && fby1 > fby0 && w <= sizeof row) {
		int rowh = sizeof row / w;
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

#define W9_IDLE 5000L
static int w9ready;

/* wait ms milliseconds without a descriptor */
static void w9pause(ms)
long ms;
{
	struct timeval t;

	if (ms <= 0)
		return;
	t.tv_sec = ms / 1000;
	t.tv_usec = (ms % 1000) * 1000;
	select(0, NOMASK, NOMASK, NOMASK, &t);
}

/* A readiness notification with no packets can be spurious. Pause only
 * in that case (or on an unusable descriptor), not on normal delivery. */
static void w9wait(fd, ms)
int fd;
long ms;
{
	fd_set fds;
	struct timeval t;
	int r;

	if (ms <= 0)
		return;
	if (w9ready) {
		w9ready = 0;
		w9pause(ms < 20 ? ms : 20);
		return;
	}
	if (fd < 0 || fd >= FD_SETSIZE) {
		w9pause(ms < 100 ? ms : 100);
		return;
	}
	FD_ZERO(&fds);
	FD_SET(fd, &fds);
	t.tv_sec = ms / 1000;
	t.tv_usec = (ms % 1000) * 1000;
	r = select(fd + 1, &fds, NOMASK, NOMASK, &t);
	if (r > 0)
		w9ready = 1;
	else if (r < 0 && errno != EINTR)
		w9pause(ms < 100 ? ms : 100);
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
	case K_STOP:
		return key(e, 27);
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
	winput_conf(wd, K_TRACK, obut != 0);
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

	geometry_checked = g_ms();
	if (wgetcoords(wd, &x, &y, &w, &h, &dx, &dy, &rw, &rh) != 0)
		return 0;
	if (w <= 0 || h <= 0 || w > rw || h > rh)
		return 0;
	if (w == fbw && h == fbh)
		return 0;
	if (fb_size(w, h) < 0) {
		fprintf(stderr, "archaic: cannot resize framebuffer to %dx%d\n", w, h);
		wsize(wd, fbw, fbh);
		return 0;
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
	case K_USELECTED:
	case K_OVERFLOW:
		/* The release may have been lost; stop tracking until a new press. */
		obut = 0;
		winput_conf(wd, K_TRACK, 0);
		return 0;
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
	case K_SB_ARROW:
		if (p->y)
			return scrl(e, p->y, S_STEP);
		return 0;
	case K_ELEV_CT:
		if (p->x == SCROLLBAR_V)
			return scrl(e, p->y, S_TO);
		return 0;
	case K_SIZE_LR_CT:
	case K_SELECTED:
	case K_MOVE_CT:
		return newsize(e);
	case K_REPAINT:
	case K_ICON_EXP:
		if (newsize(e))
			return 1;
		fbx0 = fby0 = 0;
		fbx1 = fbw;
		fby1 = fbh;
		g_flush();
		return 0;
	case K_DESTROY:
		dead = 1;
		e->type = E_QUIT;
		return 1;
	}
	return 0;
}

int g_event(e, wait)
Event *e;
int wait;
{
	long start = g_ms(), now, elapsed;

	if (wd < 0 || dead)
		return 0;

	for (;;) {
		while (iev < nev)
			if (packet(e, &ev[iev++]))
				return 1;
		nev = winput_read(wd, ev, 25);
		iev = 0;
		if (nev > 0) {
			w9ready = 0;
			continue;
		}
		nev = 0;
		if (g_ms() < geometry_checked || g_ms() - geometry_checked >= 5000L)
			if (newsize(e))
				return 1;
		now = g_ms();
		elapsed = now >= start ? now - start : 0;
		if (!wait || (wait == 2 && elapsed >= 100))
			return 0;
		w9wait(wd, wait == 2 ? 100L - elapsed : W9_IDLE);
	}
}
