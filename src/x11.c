/* x11.c - Archaic's display for X11: Xlib only, calls that X11R2
 * already had. One font. Xlib has no scroll bars: Archaic draws its own
 * (g_bar). Page Up, Page Down and the up and down arrows scroll. Also
 * DECwindows on VMS (VMS: see the includes).
 *
 * The colors are the default visual's. Black and white (depth 1): the
 * pictures in 1 bit. TrueColor (and DirectColor): each color's pixel
 * from the visual's masks. A colormap (PseudoColor, StaticColor, the
 * grays): only the colors that a picture uses are allocated
 * (XAllocColor), when it is drawn, shared with the other programs; when
 * the colormap is full, the nearest color it has. A new palette's colors
 * free the last ones. WRP's pictures of 216 colors (GIP) have the web
 * colors: the same palette on every page, so its colors stay allocated,
 * and a page of text takes 20 to 90 cells.
 */
#include "archaic.h"
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/Xatom.h>
#include <X11/keysym.h>
#ifdef VMS
/* VMS 5.5 (DEC C, DECwindows XUI): the headers have no folders (X11 is
 * a logical name: mkvms.com); no gettimeofday() (ftime instead). The
 * display's ConnectionNumber is an event flag, not a file: select()
 * takes only sockets, so g_fd is -1 and a wait for the display polls */
#include <timeb.h>
#define FTIME
#define NOSELECT
int lib$wait();
#else
#ifdef M_XENIX
/* XENIX: Xlib.h has sys/types.h, which fails a second time; struct
 * timeval is in sys/select.h; no gettimeofday() (ftime instead) */
#include <sys/select.h>
#include <sys/timeb.h>
#define FTIME
#else
#include <sys/types.h>
#include <sys/time.h>
#endif
#ifdef _AIX
#include <sys/select.h>	/* AIX 3: fd_set is here */
#endif
#ifdef PTX4
#include <sys/select.h>	/* DYNIX/ptx: fd_set is here */
#endif
#ifdef ISC
#include <sys/bsdtypes.h>	/* INTERACTIVE UNIX: fd_set is here */
#endif
#ifdef UNIOS
/* UniOS-U (mkunios): select() takes int masks, for 32 files at most */
typedef struct fd_set {
	int fds_bits[1];
} fd_set;
#define FD_ZERO(p) ((p)->fds_bits[0] = 0)
#define FD_SET(n, p) ((p)->fds_bits[0] |= 1 << (n))
#endif
#endif

/* the bits_per_pixel of an XImage with 8 bits a pixel. OMRON's Xlib
 * (UniOS-U) says 8 * 8 */
#ifdef UNIOS
#define PIX8 64
#else
#define PIX8 8
#endif
#ifndef NOUNISTD
#include <unistd.h>
#endif

#ifdef NOPROTO
char *malloc();
void free();
#else
#include <stdlib.h>
#endif

static Display *dpy;
static Window win;
static GC gc, bgc;			/* bgc: for g_bits */
static XFontStruct *font;
static int scr, ww, wh;
static unsigned long black, white;
static Atom wmdel;
static Visual *vis;
static Colormap cmap;
static int depth, truec;		/* truec: TrueColor or DirectColor */
static unsigned char ppal[768];		/* the colors pmap is for */
static unsigned long pmap[256];		/* their pixels */
static unsigned char got[256];		/* pmap[i] is set (getcols) */
static int pvalid;
static unsigned long cells[256];	/* the cells allocated for them */
static int ncells;
static XColor *cmc;			/* the colormap's colors, for the nearest */
static int ncmc;

int g_bar = 1;

void g_sbar(pos, max, vis)
long pos, max, vis;
{
}

int g_open(geom, w, h)
char *geom;
int *w, *h;
{
	static XSizeHints hints;
	static XWMHints wmh;
	static XGCValues gv;
	static char *names[] = { "6x13", "fixed", "9x15" };
	Atom proto;
	int x = 0, y = 0, m, i;
	unsigned int gw = 640, gh = 400;

	dpy = XOpenDisplay((char *)0);
	if (!dpy)
		return -1;
	scr = DefaultScreen(dpy);
	black = BlackPixel(dpy, scr);
	white = WhitePixel(dpy, scr);
	vis = DefaultVisual(dpy, scr);
	depth = DefaultDepth(dpy, scr);
	cmap = DefaultColormap(dpy, scr);
	truec = vis->class == TrueColor || vis->class == DirectColor;
	if (geom) {
		m = XParseGeometry(geom[0] == '=' ? geom + 1 : geom, &x, &y, &gw, &gh);
		if (m & XNegative)
			x += DisplayWidth(dpy, scr) - (int)gw - 2;
		if (m & YNegative)
			y += DisplayHeight(dpy, scr) - (int)gh - 2;
	}
	for (i = 0; i < 3 && !font; ++i)
		font = XLoadQueryFont(dpy, names[i]);
	if (!font)
		return -1;
	win = XCreateSimpleWindow(dpy, RootWindow(dpy, scr), x, y, gw, gh, 1,
		black, white);
	hints.flags = USPosition | USSize;
	hints.x = x;
	hints.y = y;
	hints.width = gw;
	hints.height = gh;
	XSetNormalHints(dpy, win, &hints);
	/* ICCCM: the window wants the keys. OpenWindows' olwm gives them only
	 * to a window that says so */
	wmh.flags = InputHint;
	wmh.input = True;
	XSetWMHints(dpy, win, &wmh);
	XStoreName(dpy, win, "Archaic");
	XSelectInput(dpy, win, ExposureMask | KeyPressMask | ButtonPressMask |
		ButtonReleaseMask | ButtonMotionMask | StructureNotifyMask);
	gc = XCreateGC(dpy, win, 0L, (XGCValues *)0);
	XSetFont(dpy, gc, font->fid);
	/* no NoExpose events from g_bits: g_copy waits for its own */
	gv.graphics_exposures = False;
	gv.foreground = black;
	gv.background = white;
	bgc = XCreateGC(dpy, win, (unsigned long)(GCGraphicsExposures |
		GCForeground | GCBackground), &gv);
	/* the window manager's close button (ICCCM, X11R4 and later) */
	proto = XInternAtom(dpy, "WM_PROTOCOLS", False);
	wmdel = XInternAtom(dpy, "WM_DELETE_WINDOW", False);
	XChangeProperty(dpy, win, proto, XA_ATOM, 32, PropModeReplace,
		(unsigned char *)&wmdel, 1);
	XMapWindow(dpy, win);
	*w = ww = gw;
	*h = wh = gh;
	return 0;
}

void g_close()
{
	if (dpy)
		XCloseDisplay(dpy);
	dpy = 0;
}

void g_title(s)
char *s;
{
	XStoreName(dpy, win, s);
}

void g_fill(x, y, w, h, c)
int x, y, w, h, c;
{
	XSetForeground(dpy, gc, c ? black : white);
	XFillRectangle(dpy, win, gc, x, y, (unsigned)w, (unsigned)h);
}

void g_invert(x, y, w, h)
int x, y, w, h;
{
	XSetFunction(dpy, gc, GXxor);
	XSetForeground(dpy, gc, black ^ white);
	XFillRectangle(dpy, win, gc, x, y, (unsigned)w, (unsigned)h);
	XSetFunction(dpy, gc, GXcopy);
}

void g_text(x, y, s, n, inv)
int x, y, n, inv;
char *s;
{
	XSetForeground(dpy, gc, inv ? white : black);
	XSetBackground(dpy, gc, inv ? black : white);
	XDrawImageString(dpy, win, gc, x, y + font->ascent, s, n);
}

int g_textw(s, n)
char *s;
int n;
{
	return XTextWidth(font, s, n);
}

void g_font(height, base)
int *height, *base;
{
	*height = font->ascent + font->descent;
	*base = font->ascent;
}

/* rows of 1-bit pixels, 1 black, high bit left. They go into a pixmap
 * first, then to the window. IBM's X server on AIX PS/2 lost pixels of
 * 1-bit pictures put straight into a window (with XPutImage or
 * XCopyPlane), at most places that do not start on a byte of the
 * screen: WRP's buttons lost the right part of their pictures. */
void g_bits(x, y, w, h, bits, bpl)
int x, y, w, h, bpl;
unsigned char *bits;
{
	XImage *im;
	Pixmap pm;

	if (w <= 0 || h <= 0)
		return;
	im = XCreateImage(dpy, vis, 1, XYBitmap, 0, (char *)bits,
		(unsigned)w, (unsigned)h, 8, bpl);
	if (!im)
		return;
	im->byte_order = MSBFirst;
	im->bitmap_bit_order = MSBFirst;
	pm = XCreatePixmap(dpy, win, (unsigned)w, (unsigned)h,
		(unsigned)depth);
	XPutImage(dpy, pm, bgc, im, 0, 0, 0, 0, (unsigned)w, (unsigned)h);
	XCopyArea(dpy, pm, win, bgc, 0, 0, (unsigned)w, (unsigned)h, x, y);
	XFreePixmap(dpy, pm);
	im->data = 0;
	XDestroyImage(im);
}

/* the colors: 2 (depth 1), the colormap's size, or 2 to the depth */
long g_colors()
{
	if (depth <= 1)
		return 2L;
	if (truec)
		return 1L << (depth > 24 ? 24 : depth);
	return vis->map_entries > 2 ? (long)vis->map_entries : 2L;
}

/* v (0 to 255) in the field of a TrueColor pixel that mask has */
static unsigned long field(v, mask)
int v;
unsigned long mask;
{
	int s = 0;

	if (!mask)
		return 0;
	while (!(mask & 1)) {
		mask >>= 1;
		++s;
	}
	return ((unsigned long)v * mask + 127) / 255 << s;
}

/* the colormap's cell nearest to r, g, b (0 to 255) */
static unsigned long nearest(r, g, b)
int r, g, b;
{
	long d, best = -1;
	unsigned long p = black;
	int i, n, dr, dg, db;

	if (!cmc) {			/* what the colormap has now */
		n = vis->map_entries > 4096 ? 4096 : vis->map_entries;
		cmc = (XColor *)malloc((unsigned)n * sizeof *cmc);
		if (!cmc)
			return black;
		for (i = 0; i < n; ++i)
			cmc[i].pixel = i;
		XQueryColors(dpy, cmap, cmc, n);
		ncmc = n;
	}
	for (i = 0; i < ncmc; ++i) {
		dr = (cmc[i].red >> 8) - r;
		dg = (cmc[i].green >> 8) - g;
		db = (cmc[i].blue >> 8) - b;
		d = (long)dr * dr + (long)dg * dg + (long)db * db;
		if (best < 0 || d < best) {
			best = d;
			p = cmc[i].pixel;
		}
	}
	return p;
}

/* pmap: the pixel of each color of pal, unless pal is the last one. With a
 * colormap, a new pal frees the cells of the last one, and getcols gets
 * the cells for the colors that a picture uses */
static void mappal(pal)
unsigned char *pal;
{
	int i;

	for (i = 0; i < 768 && pal[i] == ppal[i]; ++i)
		;
	if (pvalid && i == 768)
		return;
	for (i = 0; i < 768; ++i)
		ppal[i] = pal[i];
	pvalid = 1;
	if (truec) {
		for (i = 0; i < 256; ++i)
			pmap[i] = field(pal[3 * i], vis->red_mask) |
				field(pal[3 * i + 1], vis->green_mask) |
				field(pal[3 * i + 2], vis->blue_mask);
		return;
	}
	if (ncells && (vis->class == PseudoColor || vis->class == GrayScale))
		XFreeColors(dpy, cmap, cells, ncells, 0L);
	ncells = 0;
	if (cmc)
		free((char *)cmc);
	cmc = 0;
	for (i = 0; i < 256; ++i)
		got[i] = 0;
}

/* a cell for each color of the palette (ppal) that w x h pixels use, and
 * that has none yet. A palette of 216 colors takes only the cells that
 * its pictures need, not 216: the other programs keep the rest */
static void getcols(pix, w, h, bpl)
unsigned char *pix;
int w, h, bpl;
{
	static unsigned char use[256];
	unsigned char *b;
	XColor c;
	int i, j;

	if (truec)
		return;
	for (i = 0; i < 256; ++i)
		use[i] = 0;
	for (j = 0; j < h; ++j)
		for (b = pix + (long)j * bpl, i = 0; i < w; ++i)
			use[b[i]] = 1;
	for (i = 0; i < 256; ++i) {
		if (!use[i] || got[i])
			continue;
		got[i] = 1;
		for (j = 0; j < 256; ++j)	/* the same color as one set */
			if (got[j] && j != i && ppal[3 * j] == ppal[3 * i] &&
				ppal[3 * j + 1] == ppal[3 * i + 1] &&
				ppal[3 * j + 2] == ppal[3 * i + 2])
				break;
		if (j < 256) {
			pmap[i] = pmap[j];
			continue;
		}
		c.red = ppal[3 * i] * 257;
		c.green = ppal[3 * i + 1] * 257;
		c.blue = ppal[3 * i + 2] * 257;
		c.flags = DoRed | DoGreen | DoBlue;
		if (XAllocColor(dpy, cmap, &c)) {
			pmap[i] = c.pixel;
			cells[ncells++] = c.pixel;
		} else
			pmap[i] = nearest(ppal[3 * i], ppal[3 * i + 1],
				ppal[3 * i + 2]);
	}
}

/* rows of 8-bit color numbers; pal: the red, green, blue of each */
void g_pix(x, y, w, h, pix, bpl, pal)
int x, y, w, h, bpl;
unsigned char *pix, *pal;
{
	static int one = 1;
	XImage *im;
	unsigned char *b;
	unsigned int *d;
	char *d8;
	int i, j, iw = w;
#ifdef UNIOS
	XRectangle clip;

	/* OMRON's Xlib fills a line up to 32 bytes, its server wants 32 bits:
	 * so the picture gets a width of 32, 64, 96 ..., and a clip */
	iw = (w + 31) & ~31;
#endif

	if (w <= 0 || h <= 0)
		return;
	mappal(pal);
	getcols(pix, w, h, bpl);
	im = XCreateImage(dpy, vis, (unsigned)depth, ZPixmap, 0, (char *)0,
		(unsigned)iw, (unsigned)h, 32, 0);
	if (!im)
		return;
	im->data = (char *)malloc((unsigned)((long)im->bytes_per_line * h));
	if (!im->data) {
		XDestroyImage(im);
		return;
	}
	/* 32 bits a pixel: written in this machine's order, Xlib turns
	 * them round for the server if it needs to */
	if (im->bits_per_pixel == 32 && sizeof *d == 4)
		im->byte_order = *(char *)&one ? LSBFirst : MSBFirst;
	for (j = 0; j < h; ++j) {
		b = pix + (long)j * bpl;
		d8 = im->data + (long)j * im->bytes_per_line;
		d = (unsigned int *)d8;
		if (im->bits_per_pixel == 32 && sizeof *d == 4)
			for (i = 0; i < w; ++i)
				d[i] = (unsigned int)pmap[b[i]];
		else if (im->bits_per_pixel == PIX8)
			for (i = 0; i < w; ++i)
				d8[i] = (char)pmap[b[i]];
		else
			for (i = 0; i < w; ++i)
				XPutPixel(im, i, j, pmap[b[i]]);
	}
#ifdef UNIOS
	clip.x = clip.y = 0;
	clip.width = w;
	clip.height = h;
	XSetClipRectangles(dpy, gc, x, y, &clip, 1, Unsorted);
#endif
	XPutImage(dpy, win, gc, im, 0, 0, x, y, (unsigned)iw, (unsigned)h);
#ifdef UNIOS
	XSetClipMask(dpy, gc, None);
#endif
	XDestroyImage(im);		/* and its data */
}

/* g_copy waits for the server's answer to its copy: NoExpose, or
 * GraphicsExpose for the parts that were covered. An Expose before it
 * was a part that was white when it was copied. */
static int cbad;

static Bool copied(d, e, a)
Display *d;
XEvent *e;
char *a;
{
	if (e->type == Expose)
		cbad = 1;
	return e->type == NoExpose || e->type == GraphicsExpose;
}

/* a scroll: the pixels move, and do not flicker. 0 if a part did not
 * come: main.c draws all of it again */
int g_copy(x, y, w, h, dy)
int x, y, w, h, dy;
{
	static XEvent ev;

	cbad = 0;
	XCopyArea(dpy, win, win, gc, x, y, (unsigned)w, (unsigned)h, x,
		y + dy);
	for (;;) {
		XIfEvent(dpy, &ev, copied, (char *)0);
		if (ev.type == NoExpose)
			break;
		cbad = 1;
		if (ev.xgraphicsexpose.count == 0)
			break;
	}
	return !cbad;
}

void g_flush()
{
	XFlush(dpy);
}

int g_fd()
{
#ifdef NOSELECT
	return -1;
#else
	return dpy ? ConnectionNumber(dpy) : -1;
#endif
}

/* wait at most 1/10 s for an event: 1 if one came */
static int xwait()
{
#ifdef NOSELECT
	/* VMS: LIB$WAIT's seconds are an F_floating number */
	static float t = 0.02;
	int i;

	for (i = 0; i < 5; ++i) {
		lib$wait(&t);
		if (XPending(dpy))
			return 1;
	}
	return 0;
#else
	fd_set r;
	struct timeval tv;
	int fd;

	fd = ConnectionNumber(dpy);
	FD_ZERO(&r);
	FD_SET(fd, &r);
	tv.tv_sec = 0;
	tv.tv_usec = 100000L;
	return select(fd + 1, &r, (fd_set *)0, (fd_set *)0, &tv) > 0 &&
		XPending(dpy);
#endif
}

/* a clock in milliseconds (for the spinner) */
long g_ms()
{
#ifdef FTIME
	static struct timeb tb;

	ftime(&tb);
	return ((long)tb.time % 1000000L) * 1000L + tb.millitm;
#else
	struct timeval tv;

	gettimeofday(&tv, (struct timezone *)0);
	return (tv.tv_sec % 1000000L) * 1000L + tv.tv_usec / 1000;
#endif
}

int g_event(e, wait)
Event *e;
int wait;
{
	static XEvent ev, nx;
	static char s[8];
	KeySym ks;
	int n;

	for (;;) {
		if (!wait && !XPending(dpy))
			return 0;
		if (wait == 2 && !XPending(dpy) && !xwait())	/* 1/10 s at most */
			return 0;
		XNextEvent(dpy, &ev);
		switch (ev.type) {
		case Expose:
			e->type = E_EXPOSE;
			e->x = ev.xexpose.x;
			e->y = ev.xexpose.y;
			e->w = ev.xexpose.width;
			e->h = ev.xexpose.height;
			return 1;
		case KeyPress:
			n = XLookupString(&ev.xkey, s, (int)sizeof s, &ks,
				(XComposeStatus *)0);
			/* Page Up and Down (Prev and Next on HP's keyboards)
			 * scroll a window, the arrows a quarter of it */
			if (ks == XK_Prior || ks == XK_Next || ks == XK_Up ||
				ks == XK_Down) {
				e->type = E_SCROLL;
				e->x = 0;
				e->y = ks == XK_Prior || ks == XK_Up ? -1 : 1;
				e->key = ks == XK_Prior || ks == XK_Next ?
					S_PAGE : S_STEP;
				return 1;
			}
			if (n > 0) {
				e->type = E_KEY;
				e->key = s[0] & 0377;
				return 1;
			}
			break;
		case ButtonPress:
			e->type = E_DOWN;
			e->x = ev.xbutton.x;
			e->y = ev.xbutton.y;
			e->key = ev.xbutton.button;
			if (e->key == 4 || e->key == 5) {	/* the wheel */
				e->type = E_SCROLL;
				e->y = e->key == 4 ? -1 : 1;
				e->key = S_STEP;
			}
			return 1;
		case ButtonRelease:
			if (ev.xbutton.button > 3)	/* the wheel */
				break;
			e->type = E_UP;
			e->x = ev.xbutton.x;
			e->y = ev.xbutton.y;
			e->key = ev.xbutton.button;
			return 1;
		case MotionNotify:
			/* a button is down; only the last place counts */
			while (XPending(dpy)) {
				XPeekEvent(dpy, &nx);
				if (nx.type != MotionNotify)
					break;
				XNextEvent(dpy, &ev);
			}
			e->type = E_MOVE;
			e->x = ev.xmotion.x;
			e->y = ev.xmotion.y;
			e->key = 0;
			return 1;
		case ConfigureNotify:
			if (ev.xconfigure.width != ww || ev.xconfigure.height != wh) {
				e->type = E_SIZE;
				e->w = ww = ev.xconfigure.width;
				e->h = wh = ev.xconfigure.height;
				return 1;
			}
			break;
		case ClientMessage:
			if ((Atom)ev.xclient.data.l[0] == wmdel) {
				e->type = E_QUIT;
				return 1;
			}
			break;
		}
	}
}
