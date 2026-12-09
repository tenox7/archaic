/* uis.c - Archaic's display for VWS (UIS), DEC's window system before
 * DECwindows: VMS 4 and 5 on a VAXstation (QVSS black and white, QDSS
 * (GPX) of 4 or 8 planes). Built with mkvws.com: on VMS 5.4 (VWS 4.3) and
 * 5.5-2 (VWS 4.5) with VAX C 3.2 and UCX (nsock.c), and on MicroVMS 4.7
 * (VWS 3.2) with VAX C 2.4 and CMU-OpenVMS/IP 6.3 (ncmu.c).
 *
 * What is special there:
 * - Archaic draws with the UISDC routines: device coordinates, pixels,
 *   with 0,0 at the bottom left of the window. Archaic's row y is row
 *   wh - y of UIS; a rectangle x, y, w x h is x, wh - y - h to x + w,
 *   wh - y there.
 * - The virtual display keeps no display list: UIS keeps no copy of
 *   what Archaic draws. VWS keeps the covered parts of the window
 *   itself, so there is no E_EXPOSE.
 * - Colors: the window has a virtual color map of 12 on a 4-plane GPX
 *   (16 less the 4 that VWS keeps for the screen, the borders and the
 *   pointer). 0 is white, 1 black, 2 to 11 a picture's colors (WRP
 *   sends pictures of 12 colors: see mappal). VWS loads the map of the
 *   active window: the other windows may show wrong colors meanwhile.
 * - Pictures and fills: UISDC$IMAGE, 1 bit (g_bits, g_fill, g_invert)
 *   or 8 bits (g_pix) a pixel. The rows follow each other with no
 *   alignment, the first pixel in the low bit. 8 bits need the writing
 *   mode UIS$C_MODE_COPY: the default one (overlay) draws only bit 0.
 * - Text: the font DTABER0003WK00PG (15 pixels, proportional), drawn
 *   in replace mode (the cell's 0 bits get the background color).
 * - Input comes in ASTs: keys, buttons, moves (while a button is
 *   down), a new size, the close. The ASTs put the events in a queue,
 *   and SYS$WAKE ends g_event's SYS$HIBER. The keyboard comes to the
 *   window when its KB box is clicked (or with the Cycle key, F5).
 * - Keys: the LK201's Prev Screen and Next Screen scroll a window, the
 *   arrows up and down a quarter of it, Find goes to the top. F11 is
 *   Esc (stops a load).
 * - No file for the network's select() (g_fd -1): nsock.c and ncmu.c
 *   look at the queue between their waits (ui_poll).
 */
#include "archaic.h"
#include <sys$library:uisentry.h>
#include <sys$library:uisusrdef.h>
#include <descrip.h>
#include <timeb.h>

#define FONT "DTABER0003WK00PG0001UZZZZ02A000"
#define NCMS 12			/* the most colors */
#define BAND 16384		/* bytes of a picture at a time */
#define QLEN 64			/* events */

/* attribute blocks */
#define A_TEXT 1		/* black text on white */
#define A_INV 2			/* white text on black */
#define A_BITS 3		/* 1-bit pictures: 1 black, 0 white */
#define A_PIX 4			/* 8-bit pictures: the numbers are colors */
#define A_F0 5			/* white fill */
#define A_F1 6			/* black fill */
#define A_XOR 7			/* invert */

static $DESCRIPTOR(ws, "SYS$WORKSTATION");
static $DESCRIPTOR(fdsc, FONT);
static struct dsc$descriptor_s tdsc;	/* text for UIS */
static unsigned long vd, wd, kb, vcm;
static int ww, wh;			/* the window's size */
static float xres, yres;		/* pixels a centimeter */
static int ncms;			/* colors in the map: 12, or 2 */
static int fh = 15, fb = 13;		/* the font's height and baseline */
static int cw[256];			/* each character's width */
static unsigned char band[BAND];	/* a picture's rows for UIS */
static unsigned char ones[BAND];	/* all bits set: the fills */
static unsigned char rev[256];		/* a byte's bits the other way round */
static unsigned char cmap[256];		/* a picture's color numbers here */
static unsigned char ppal[768];		/* the palette mapped last */
static int pvalid;
static float cr[NCMS], cg[NCMS], cb[NCMS];	/* the map, 0 to 1 */
static int ir[NCMS], ig[NCMS], ib[NCMS];	/* the same, 0 to 255 */
static char tbuf[256];

/* the events from the ASTs */
static Event q[QLEN];
static int qhead, qtail;
static unsigned long keybuf, btnbuf;
static int bdown;			/* a button is down */
static int moved, mx, my;		/* the last place it was moved to */
static int resized, closed;
static float rax, ray, rw, rh, rx1, ry1, rx2, ry2;	/* resize AST's */

int g_bar = 1;

void g_sbar(pos, max, vis)
long pos, max, vis;
{
}

static void push(t, x, y, k)
int t, x, y, k;
{
	int n = (qtail + 1) % QLEN;

	if (n == qhead)			/* full: it is lost */
		return;
	q[qtail].type = t;
	q[qtail].x = x;
	q[qtail].y = y;
	q[qtail].w = q[qtail].h = 0;
	q[qtail].key = k;
	qtail = n;
	sys$wake(0, 0);
}

/* keybuf: the key's code in the low word (a character, or 0x100 and up
 * for the LK201's other keys), bit 31 down, bits 28, 29 Shift, Ctrl */
static void kbast(p)
int p;
{
	unsigned long k = keybuf;
	int c = (int)(k & 0xffff);

	if (!(k & 0x80000000))
		return;
	switch (c) {
	case 0x112:			/* up */
		push(E_SCROLL, 0, -1, S_STEP);
		break;
	case 0x113:			/* down */
		push(E_SCROLL, 0, 1, S_STEP);
		break;
	case 0x13b:			/* Prev Screen */
		push(E_SCROLL, 0, -1, S_PAGE);
		break;
	case 0x13c:			/* Next Screen */
		push(E_SCROLL, 0, 1, S_PAGE);
		break;
	case 0x137:			/* Find: the top */
		push(E_SCROLL, 0, 0, S_TO);
		break;
	case 0x123:			/* F11: Esc */
		push(E_KEY, 0, 0, 033);
		break;
	default:
		if (c < 0x100)
			push(E_KEY, 0, 0, c);
		break;
	}
}

/* btnbuf: 0x190 left, 0x191 middle, 0x192 right; bit 31 down */
static void btnast(p)
int p;
{
	unsigned long b = btnbuf;
	long x = 0, y = 0;
	int k = (int)(b & 0xff) - 0x90 + 1;

	uisdc$get_pointer_position(&wd, &x, &y);
	if (k < 1 || k > 3)
		k = 1;
	bdown = (b & 0x80000000) != 0;
	moved = 0;
	push(bdown ? E_DOWN : E_UP, (int)x, wh - (int)y, k);
}

/* the pointer moved in the window: only the last place counts */
static void movast(p)
int p;
{
	long x = 0, y = 0;

	if (!bdown)
		return;
	uisdc$get_pointer_position(&wd, &x, &y);
	mx = (int)x;
	my = wh - (int)y;
	moved = 1;
	sys$wake(0, 0);
}

/* a new size from the window's menu: with this AST, VWS leaves the
 * resize to the program */
static void resast(p)
int p;
{
	uis$resize_window(&vd, &wd, &rax, &ray, &rw, &rh, &rx1, &ry1, &rx2,
		&ry2);
	resized = 1;
	sys$wake(0, 0);
}

static void closeast(p)
int p;
{
	closed = 1;
	sys$wake(0, 0);
}

static void movearea()
{
	long x1 = 0, y1 = 0, x2 = ww, y2 = wh;

	uisdc$set_pointer_ast(&wd, &movast, &0, &x1, &y1, &x2, &y2);
}

/* the viewport's size in pixels */
static void vpsize()
{
	float w, h;

	uis$get_viewport_size(&wd, &w, &h);
	ww = (int)(w * xres + 0.5);
	wh = (int)(h * yres + 0.5);
}

static int atoin(s, e)
char *s, **e;
{
	int n = 0;

	while (*s >= '0' && *s <= '9')
		n = n * 10 + *s++ - '0';
	*e = s;
	return n;
}

static void atb(a, mode, wi, bi)
int a, mode, wi, bi;
{
	long la = a, m = mode, w = wi, b = bi;

	uis$set_writing_mode(&vd, &la, &la, &m);
	uis$set_writing_index(&vd, &la, &la, &w);
	uis$set_background_index(&vd, &la, &la, &b);
}

int g_open(geom, w, h)
char *geom;
int *w, *h;
{
	float sw, sh, x1 = 0, y1 = 0, x2, y2, wcm, hcm;
	long pw, ph, type, indices, colors, maps, rb, gb, bb, ibits, res, regen;
	long a, z = 0, i, n, mw, mh;
	char *e;
	int gw, gh;

	if (!uis$get_display_size(&ws, &sw, &sh, &xres, &yres, &pw, &ph))
		return -1;
	if (xres <= 0 || yres <= 0)
		return -1;
	gw = (int)pw * 85 / 100;
	gh = (int)ph * 80 / 100;
	if (geom) {			/* WxH, the rest left out */
		if (*geom == '=')
			++geom;
		n = atoin(geom, &e);
		if (n > 0 && (*e == 'x' || *e == 'X')) {
			gw = (int)n;
			gh = atoin(e + 1, &e);
		}
	}
	if (gw < 200)
		gw = 200;
	if (gh < 100)
		gh = 100;
	indices = res = 0;
	uis$get_hw_color_info(&ws, &type, &indices, &colors, &maps, &rb, &gb,
		&bb, &ibits, &res, &regen);
	ncms = (int)(indices - res);
	if (ncms > NCMS)
		ncms = NCMS;
	if (ncms < 3)
		ncms = 2;
	n = ncms;
	vcm = uis$create_color_map(&n);
	x2 = gw;
	y2 = gh;
	wcm = gw / xres;
	hcm = gh / yres;
	vd = uis$create_display(&x1, &y1, &x2, &y2, &wcm, &hcm, &vcm);
	uis$disable_display_list(&vd);
	ir[0] = ig[0] = ib[0] = 255;
	cr[0] = cg[0] = cb[0] = 1.0;
	ir[1] = ig[1] = ib[1] = 0;
	cr[1] = cg[1] = cb[1] = 0.0;
	n = 2;
	uis$set_colors(&vd, &z, &n, cr, cg, cb);
	a = A_TEXT;
	uis$set_font(&vd, &z, &a, &fdsc);
	atb(A_TEXT, UIS$C_MODE_REPL, 1, 0);
	a = A_INV;
	uis$set_font(&vd, &z, &a, &fdsc);
	atb(A_INV, UIS$C_MODE_REPL, 0, 1);
	atb(A_BITS, UIS$C_MODE_REPL, 1, 0);
	atb(A_PIX, UIS$C_MODE_COPY, 1, 0);
	atb(A_F0, UIS$C_MODE_REPL, 0, 0);
	atb(A_F1, UIS$C_MODE_REPL, 1, 1);
	atb(A_XOR, UIS$C_MODE_XOR, 1, 0);
	tdsc.dsc$w_length = 7;
	tdsc.dsc$b_dtype = DSC$K_DTYPE_T;
	tdsc.dsc$b_class = DSC$K_CLASS_S;
	tdsc.dsc$a_pointer = "Archaic";
	wd = uis$create_window(&vd, &ws, &tdsc);
	if (!wd)
		return -1;
	vpsize();
	/* the font: its height, and each character's width */
	mh = 0;
	uis$get_font_attributes(&fdsc, &a, &n, &mh);
	if (mh > 0 && a > 0) {
		fh = (int)mh;
		fb = (int)a;
	}
	tdsc.dsc$w_length = 1;
	tdsc.dsc$a_pointer = tbuf;
	a = A_TEXT;
	for (i = 0; i < 256; ++i) {
		tbuf[0] = (char)i;
		mw = 0;
		if (i >= ' ' && i != 0177 && (i < 0200 || i >= 0240))
			uisdc$measure_text(&wd, &a, &tdsc, &mw, &mh);
		cw[i] = (int)mw;
	}
	for (i = 0; i < 256; ++i) {
		for (n = a = 0; n < 8; ++n)
			if (i & (1 << n))
				a |= 0x80 >> n;
		rev[i] = (unsigned char)a;
	}
	for (i = 0; i < BAND; ++i)
		ones[i] = 0377;
	kb = uis$create_kb(&ws);
	uis$enable_kb(&kb, &wd);
	uis$set_kb_ast(&kb, &kbast, &z, &keybuf);
	uisdc$set_button_ast(&wd, &btnast, &z, &btnbuf);
	movearea();
	uis$set_resize_ast(&vd, &wd, &resast, &z, &rax, &ray, &rw, &rh, &rx1,
		&ry1, &rx2, &ry2);
	uis$set_close_ast(&wd, &closeast, &z);
	*w = ww;
	*h = wh;
	return 0;
}

void g_close()
{
	if (vd)
		uis$delete_display(&vd);
	vd = 0;
}

void g_title(s)
char *s;
{
	int n = strlen(s);

	if (n > 80)
		n = 80;
	tdsc.dsc$w_length = n;
	tdsc.dsc$a_pointer = s;
	uis$set_vp_title(&wd, &tdsc);
}

/* rows y to y + n - 1, w wide, from band */
static void put(x, y, w, n, bpp, a, r)
int x, y, w, n, bpp, a;
unsigned char *r;
{
	long x1 = x, y1 = wh - y - n, x2 = x + w, y2 = wh - y;
	long rw = w, rh = n, b = bpp, la = a;

	uisdc$image(&wd, &la, &x1, &y1, &x2, &y2, &rw, &rh, &b, r);
}

/* a rectangle of all ones in attribute block a */
static void rect(x, y, w, h, a)
int x, y, w, h, a;
{
	int rows, n;

	if (w <= 0 || h <= 0)
		return;
	rows = (int)(BAND * 8L / w);
	while (h > 0) {
		n = h < rows ? h : rows;
		put(x, y, w, n, 1, a, ones);
		y += n;
		h -= n;
	}
}

void g_fill(x, y, w, h, c)
int x, y, w, h, c;
{
	rect(x, y, w, h, c ? A_F1 : A_F0);
}

void g_invert(x, y, w, h)
int x, y, w, h;
{
	rect(x, y, w, h, A_XOR);
}

void g_text(x, y, s, n, inv)
int x, y, n, inv;
char *s;
{
	long tx = x, ty = wh - y, a = inv ? A_INV : A_TEXT;

	if (n <= 0)
		return;
	tdsc.dsc$w_length = n;
	tdsc.dsc$a_pointer = s;
	uisdc$text(&wd, &a, &tdsc, &tx, &ty);
}

int g_textw(s, n)
char *s;
int n;
{
	int w = 0;

	while (n-- > 0)
		w += cw[*s++ & 0377];
	return w;
}

void g_font(height, base)
int *height, *base;
{
	*height = fh;
	*base = fb;
}

/* rows of 1-bit pixels, 1 black, the high bit on the left */
void g_bits(x, y, w, h, bits, bpl)
int x, y, w, h, bpl;
unsigned char *bits;
{
	unsigned char *p, *d;
	long o;
	int rows, n, r, i, k;

	if (w <= 0 || h <= 0)
		return;
	rows = (int)(BAND * 8L / w);
	while (h > 0) {
		n = h < rows ? h : rows;
		k = (int)(((long)w * n + 7) / 8);
		if (!(w & 7)) {		/* each row starts on a byte */
			d = band;
			for (r = 0; r < n; ++r) {
				p = bits + (long)r * bpl;
				for (i = 0; i < w / 8; ++i)
					*d++ = rev[p[i]];
			}
		} else {
			for (i = 0; i < k; ++i)
				band[i] = 0;
			o = 0;
			for (r = 0; r < n; ++r) {
				p = bits + (long)r * bpl;
				for (i = 0; i < w; ++i, ++o)
					if (p[i >> 3] & (0x80 >> (i & 7)))
						band[o >> 3] |= 1 << (int)(o & 7);
			}
		}
		put(x, y, w, n, 1, A_BITS, band);
		bits += (long)n * bpl;
		y += n;
		h -= n;
	}
}

long g_colors()
{
	return (long)ncms;
}

static long dist(r, g, b, r2, g2, b2)
int r, g, b, r2, g2, b2;
{
	return (long)(r - r2) * (r - r2) + (long)(g - g2) * (g - g2) +
		(long)(b - b2) * (b - b2);
}

/* the place nearest to r, g, b among the first n of the map */
static int nearest(r, g, b, n)
int r, g, b, n;
{
	long d, best = -1;
	int i, p = 1;

	for (i = 0; i < n; ++i) {
		d = dist(r, g, b, ir[i], ig[i], ib[i]);
		if (best < 0 || d < best) {
			best = d;
			p = i;
		}
	}
	return p;
}

/* a picture's colors (but white and black) that may get a place */
static int kr[256], kg[256], kb2[256];
static int nn[256];		/* the nearest other one; -1: white or black */
static long nd[256];		/* how near */
static char gone[256];		/* it has no place: the nearest takes it */

/* color i's nearest among white, black and the others still in */
static void near1(i, n)
int i, n;
{
	long d;
	int j;

	nn[i] = -1;
	nd[i] = dist(kr[i], kg[i], kb2[i], 255, 255, 255);
	d = dist(kr[i], kg[i], kb2[i], 0, 0, 0);
	if (d < nd[i])
		nd[i] = d;
	for (j = 0; j < n; ++j) {
		if (j == i || gone[j])
			continue;
		d = dist(kr[i], kg[i], kb2[i], kr[j], kg[j], kb2[j]);
		if (d < nd[i]) {
			nd[i] = d;
			nn[i] = j;
		}
	}
}

/* cmap: each color of pal in the map, unless pal is the last one. White
 * and black have their places (0, 1). WRP's pictures have as many
 * colors as the map; if more are left than places, the color nearest
 * to another one goes, until they fit (as in sunview.c). */
static void mappal(pal)
unsigned char *pal;
{
	int i, j, n, left, r, g, b, nused;

	for (i = 0; i < 768 && pal[i] == ppal[i]; ++i)
		;
	if (pvalid && i == 768)
		return;
	for (i = 0; i < 768; ++i)
		ppal[i] = pal[i];
	pvalid = 1;
	for (n = i = 0; i < 256; ++i) {
		r = pal[3 * i];
		g = pal[3 * i + 1];
		b = pal[3 * i + 2];
		if ((r == 255 && g == 255 && b == 255) || (!r && !g && !b))
			continue;
		for (j = 0; j < n; ++j)
			if (kr[j] == r && kg[j] == g && kb2[j] == b)
				break;
		if (j == n) {
			kr[n] = r;
			kg[n] = g;
			kb2[n] = b;
			gone[n++] = 0;
		}
	}
	left = n;
	if (left > ncms - 2)
		for (i = 0; i < n; ++i)
			near1(i, n);
	while (left > ncms - 2) {
		for (j = -1, i = 0; i < n; ++i)
			if (!gone[i] && (j < 0 || nd[i] < nd[j]))
				j = i;
		gone[j] = 1;
		--left;
		for (i = 0; i < n; ++i)
			if (!gone[i] && nn[i] == j)
				near1(i, n);
	}
	for (nused = 2, i = 0; i < n; ++i)
		if (!gone[i]) {
			ir[nused] = kr[i];
			ig[nused] = kg[i];
			ib[nused] = kb2[i];
			cr[nused] = kr[i] / 255.0;
			cg[nused] = kg[i] / 255.0;
			cb[nused] = kb2[i] / 255.0;
			++nused;
		}
	for (i = 0; i < 256; ++i)
		cmap[i] = (unsigned char)nearest((int)pal[3 * i],
			(int)pal[3 * i + 1], (int)pal[3 * i + 2], nused);
	if (nused > 2) {
		long first = 2, cnt = nused - 2;

		uis$set_colors(&vd, &first, &cnt, cr + 2, cg + 2, cb + 2);
	}
}

/* rows of 8-bit color numbers; pal: the red, green, blue of each */
void g_pix(x, y, w, h, pix, bpl, pal)
int x, y, w, h, bpl;
unsigned char *pix, *pal;
{
	unsigned char *d, *p;
	int rows, n, r, i;

	if (w <= 0 || h <= 0 || ncms < 3)
		return;
	mappal(pal);
	rows = BAND / w;
	if (rows < 1)
		return;
	while (h > 0) {
		n = h < rows ? h : rows;
		d = band;
		for (r = 0; r < n; ++r) {
			p = pix + (long)r * bpl;
			for (i = 0; i < w; ++i)
				*d++ = cmap[p[i]];
		}
		put(x, y, w, n, 8, A_PIX, band);
		pix += (long)n * bpl;
		y += n;
		h -= n;
	}
}

/* move the part x, y, w x h dy rows down (up if dy < 0): VWS keeps
 * the covered parts, so the move is always right */
int g_copy(x, y, w, h, dy)
int x, y, w, h, dy;
{
	long x1 = x, y1 = wh - y - h, x2 = x + w, y2 = wh - y;
	long nx = x, ny = y1 - dy;

	if (w <= 0 || h <= 0)
		return 1;
	uisdc$move_area(&wd, &x1, &y1, &x2, &y2, &nx, &ny);
	return 1;
}

void g_flush()
{
}

int g_fd()
{
	return -1;
}

long g_ms()
{
	static struct timeb tb;

	ftime(&tb);
	return ((long)tb.time % 1000000L) * 1000L + tb.millitm;
}

static int take(e)
Event *e;
{
	if (closed) {
		e->type = E_QUIT;
		return 1;
	}
	if (resized) {
		resized = 0;
		vpsize();
		movearea();
		e->type = E_SIZE;
		e->w = ww;
		e->h = wh;
		return 1;
	}
	if (qhead != qtail) {
		*e = q[qhead];
		qhead = (qhead + 1) % QLEN;
		return 1;
	}
	if (moved) {
		moved = 0;
		e->type = E_MOVE;
		e->x = mx;
		e->y = my;
		e->key = 0;
		return 1;
	}
	return 0;
}

#ifdef VAXC
#undef main
/* main.c's main is archaic() (see archaic.h): 0 is SS$_NORMAL here,
 * the rest an error with no message */
int main(argc, argv)
int argc;
char **argv;
{
	int r = archaic(argc, argv);

	exit(r ? 0x10000002 : 1);
}
#endif

int g_event(e, wait)
Event *e;
int wait;
{
	static float t = 0.02;	/* LIB$WAIT's seconds: F_floating */
	int i;

	for (;;) {
		if (take(e))
			return 1;
		if (!wait)
			return 0;
		if (wait == 2) {	/* 1/10 s at most */
			for (i = 0; i < 5; ++i) {
				lib$wait(&t);
				if (take(e))
					return 1;
			}
			return 0;
		}
		sys$hiber();
	}
}
