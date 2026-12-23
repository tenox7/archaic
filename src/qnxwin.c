/* qnxwin.c - Archaic's display for QNX Windows (Quantum's Open Look
 * window system for QNX 2).
 *
 * A program talks to QNX Windows' server with messages, through the
 * library qwl.lib. Elements drawn with the option "!" go right to the
 * screen: the server does not keep them, and Archaic draws them again
 * when it says EXPOSED.
 * - Places and sizes are in tips: V_TPP tips are a pixel down, H_TPP one
 *   across.
 * - The elements gather in the library's buffer (DrawStart) until Draw()
 *   sends them: room() sends it before it is full.
 * - Text: the X11 6x13 font (font6x13.h), sent as a bitmap.
 * - Colors are numbers of the server's table (/windows/config/colors.cfg).
 *   Its first 39 are the windows' own colors, the others X11's names, with
 *   few grays. At the first picture with colors, Archaic sets numbers 40
 *   up to 255 to the web's 216 colors (WRP's 216n), and at the end back.
 *   A picture's colors take the nearest ones.
 * - Events: a port (QNX's signal) says that one waits, then the library
 *   asks for it. The pane's options ask for them: S the left button, a A
 *   the middle one, M the right one, u let go, B moved with a button
 *   down, t keys, x keys that are not characters (the arrows).
 */
#include <windows.h>

/* Event is a function of qwl.lib, and a type of Archaic's */
static int action(m)
EVENT_MSG *m;
{
	return Event(m);
}
#define Event AEvent
#include "archaic.h"
/* far: not in the 64 KB that all of the program's small data share */
#define font6x13 far font6x13
#include "font6x13.h"
#undef font6x13

#define BUFSZ 8000		/* the library's buffer */
#define MAXEL 6000		/* a bitmap: at most this many bytes */
#define ELHDR 100		/* more than an element's header */

extern unsigned get_ticks();

int g_bar = 1;

static int win, ww, wh;		/* the window, and its size in pixels */
static int used;		/* bytes in the library's buffer */
static long ncolors = 2;
static unsigned char far buf[MAXEL];
static char far msg[4096];	/* an event */
static unsigned char far red[256], green[256], blue[256];
static unsigned char far pens[256];	/* a picture's color -> QNX Windows' */
static unsigned char far lpal[768];	/* the colors pens is for */
static int havepal;
static unsigned far old[216 * 3];	/* the server's own colors 40 to 255 */
static int cube;		/* 1: we changed them. 2: another Archaic did */

#define CUBE0 40

/* exceptions that end Archaic: hang up, Ctrl-C, quit, term */
#define BREAKS 0x4007
extern unsigned Exc_pending[2], Exc_permit[2];	/* the kernel's */

static void room(n)
int n;
{
	if (used + n + ELHDR > BUFSZ)
		g_flush();
	used += n + ELHDR;
}

void g_flush()
{
	if (used)
		Draw();
	used = 0;
}

long g_colors()
{
	return ncolors;
}

/* the clock has 20 ticks a second */
long g_ms()
{
	return (long)get_ticks() * 50;
}

int g_fd()
{
	return -1;
}

void g_sbar(pos, max, vis)
long pos, max, vis;
{
}

static int pane()
{
	static RECT_AREA r;
	int w, h;

	if (!PaneInfo(&r, (RECT_AREA *)0, (int *)0))
		return 0;
	w = (unsigned)r.width / H_TPP;
	h = (unsigned)r.height / V_TPP;
	if (w == ww && h == wh)
		return 0;
	ww = w;
	wh = h;
	return 1;
}

static char *num(s, v)
char *s;
int *v;
{
	int n = 0;

	while (*s >= '0' && *s <= '9')
		n = n * 10 + *s++ - '0';
	*v = n;
	return s;
}

/* =WxH+X+Y: 1 if it has a place */
static int size(s, w, h, x, y)
char *s;
int *w, *h, *x, *y;
{
	if (!s)
		return 0;
	if (*s == '=')
		++s;
	if (*s >= '0' && *s <= '9') {
		s = num(s, w);
		if (*s == 'x' || *s == 'X')
			s = num(s + 1, h);
	}
	if (*s != '+')
		return 0;
	s = num(s + 1, x);
	if (*s == '+')
		num(s + 1, y);
	return 1;
}

int g_open(geom, w, h)
char *geom;
int *w, *h;
{
	static BOX dim, tpp;
	static unsigned nc;
	int gw = 800, gh = 600, x = 0, y = 0, f;

	Exc_permit[0] |= BREAKS;	/* wait in Exc_pending for g_event */
	SetName("Archaic", (char *)0);
	if (!GraphicsOpen((char *)0)) {
		fprintf(stderr, "archaic: QNX Windows does not run\n");
		return -1;
	}
	nc = 2;
	ScreenInfo((char *)0, &nc, (int *)0, (char *)0, &dim, (BOX *)0, &tpp,
		(int *)0);
	f = size(geom, &gw, &gh, &x, &y);
	if (gw < 200)
		gw = 200;
	if (gh < 100)
		gh = 100;
	if (!DrawStart((char *)0, BUFSZ) || !PictureOpen("archaic", (char *)0,
		(char *)0, WHITE, 0, (BOX *)0, (char *)0))
		return -1;
	if (f)
		WindowAt(y * V_TPP, x * H_TPP, (char *)0, (char *)0);
	win = WindowOpen("Archaic", gh * V_TPP, gw * H_TPP, "T;StMAauxB",
		"RX", "Archaic", 0);
	if (!win) {
		fprintf(stderr, "archaic: no window\n");
		return -1;
	}
	ww = gw;
	wh = gh;
	pane();
	*w = ww;
	*h = wh;
	ncolors = nc >= 256 ? 256 : 2;
	return 0;
}

/* The server's red, green and blue go from 0 to 10000, in the screen's 64
 * steps. n: the middle of a step, so that it does not get the one below */
#define STEP 156
#define SCALE(v) ((unsigned)((((v) * 63L + 127) / 255 * 10000 + 5000) / 64))
#define UNSCALE(n) ((int)(((n) / STEP) * 255L / 63))

/* read the server's colors, and set Archaic's 216 */
static void setcube()
{
	static int c[3];
	unsigned r, g, b;
	unsigned *p;
	int i, k, n = 0;

	for (i = 1, p = old; i < 256; ++i) {
		r = g = b = 0;
		ScreenColorInfo(i, (char *)0, &r, &g, &b, (char *)0);
		if (i >= CUBE0) {
			*p++ = r;
			*p++ = g;
			*p++ = b;
			k = i - CUBE0;
			c[0] = k / 36 * 51;
			c[1] = k / 6 % 6 * 51;
			c[2] = k % 6 * 51;
			for (k = 0; k < 3; ++k)
				if (p[k - 3] / STEP == SCALE(c[k]) / STEP)
					++n;
			ScreenColor(i, SCALE(c[0]), SCALE(c[1]), SCALE(c[2]),
				(char *)0, (char *)0);
		} else {
			c[0] = UNSCALE(r);
			c[1] = UNSCALE(g);
			c[2] = UNSCALE(b);
		}
		red[i] = c[0];
		green[i] = c[1];
		blue[i] = c[2];
	}
	cube = n == 3 * 216 ? 2 : 1;
}

void g_close()
{
	int i;
	unsigned *p = old;

	if (cube == 1)
		for (i = CUBE0; i < 256; ++i, p += 3)
			ScreenColor(i, p[0] + STEP / 2, p[1] + STEP / 2,
				p[2] + STEP / 2, (char *)0, (char *)0);
	cube = 0;
	if (win) {
		DialogCancel(ALL, "P");
		GraphicsClose(0);
	}
	win = 0;
}

void g_title(s)
char *s;
{
	static char t[100];
	int i;

	for (i = 0; s[i] && i < (int)sizeof t - 1; ++i)
		t[i] = s[i];
	t[i] = 0;
	g_flush();
	WindowMsg(t, (char *)0, (char *)0, (char *)0);
}

void g_fill(x, y, w, h, c)
int x, y, w, h, c;
{
	c = c ? BLACK : WHITE;
	room(0);
	SetColor("r", c);
	SetFill("r", c, 0);
	DrawAt(y * V_TPP, x * H_TPP);
	DrawRect(h * V_TPP, w * H_TPP, "!", (char *)0);
}

/* X: exclusive or, of the colors' numbers less 1: WHITE's changes BLACK's
 * 0 to its own, and back */
void g_invert(x, y, w, h)
int x, y, w, h;
{
	room(0);
	SetColor("r", WHITE);
	SetFill("r", WHITE, 0);
	DrawAt(y * V_TPP, x * H_TPP);
	DrawRect(h * V_TPP, w * H_TPP, "!X", (char *)0);
}

/* h rows of w bits, with no space between the rows: ink on paper */
static void sym(x, y, w, h, p, ink, paper)
int x, y, w, h, ink, paper;
char *p;
{
	static int col[1];
	static char *map[1];

	room(((w + 7) >> 3) * h);
	col[0] = ink;
	map[0] = p;
	SetFill("s", paper, 0);
	DrawAt(y * V_TPP, x * H_TPP);
	DrawSymbol(h, w, "!", (char *)0, 1, col, map, 0);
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

/* 4 letters are 3 bytes wide */
void g_text(x, y, s, n, inv)
int x, y, n, inv;
char *s;
{
	int k, i, r, bpl;
	unsigned char *d, *g0, *g1, *g2, *g3;

	for (; n > 0; n -= k, s += k, x += k * FONTW) {
		k = n > 160 ? 160 : n;
		bpl = (k * FONTW + 7) >> 3;
		for (i = 0; i < k; i += 4) {
			g0 = font6x13[s[i] & 0377];
			g1 = font6x13[i + 1 < k ? s[i + 1] & 0377 : ' '];
			g2 = font6x13[i + 2 < k ? s[i + 2] & 0377 : ' '];
			g3 = font6x13[i + 3 < k ? s[i + 3] & 0377 : ' '];
			d = buf + (i >> 2) * 3;
			for (r = 0; r < FONTH; ++r, d += bpl) {
				d[0] = (g0[r] & 0374) | g1[r] >> 6;
				if (i + 1 < k)
					d[1] = (g1[r] << 2 & 0360) | g2[r] >> 4;
				if (i + 2 < k)
					d[2] = (g2[r] << 4 & 0300) | g3[r] >> 2;
			}
		}
		sym(x, y, k * FONTW, FONTH, (char *)buf, inv ? WHITE : BLACK,
			inv ? BLACK : WHITE);
	}
}

void g_bits(x, y, w, h, bits, bpl)
int x, y, w, h, bpl;
unsigned char *bits;
{
	int n, k, i, b = (w + 7) >> 3;
	char *d;

	for (; h > 0; h -= n, y += n) {
		n = MAXEL / b;
		if (n > h)
			n = h;
		if (b == bpl) {
			sym(x, y, w, n, (char *)bits, BLACK, WHITE);
			bits += n * b;
			continue;
		}
		d = (char *)buf;
		for (k = 0; k < n; ++k, d += b, bits += bpl)
			memcpy(d, (char *)bits, b);
		sym(x, y, w, n, (char *)buf, BLACK, WHITE);
	}
}

/* pens: for each color of pal, the nearest one QNX Windows has */
static void setpens(pal)
unsigned char *pal;
{
	int i, j, best;
	int r, g, b, d;
	long e, m;

	for (i = 0; i < 768 && pal[i] == lpal[i]; ++i)
		;
	if (i == 768 && havepal)
		return;
	havepal = 1;
	memcpy((char *)lpal, (char *)pal, 768);
	for (i = 0; i < 256; ++i, pal += 3) {
		r = pal[0];
		g = pal[1];
		b = pal[2];
		if (i && r == pal[-3] && g == pal[-2] && b == pal[-1]) {
			pens[i] = pens[i - 1];
			continue;
		}
		best = WHITE;
		m = 1000000L;
		for (j = 1; j < 256; ++j) {
			d = r - red[j];
			e = (long)d * d * 2;
			d = g - green[j];
			e += (long)d * d * 4;
			d = b - blue[j];
			e += (long)d * d;
			if (e < m) {
				m = e;
				best = j;
				if (!e)
					break;
			}
		}
		pens[i] = best;
	}
}

void g_pix(x, y, w, h, pix, bpl, pal)
int x, y, w, h, bpl;
unsigned char *pix, *pal;
{
	static IMAGE_DEF def;
	register unsigned char *d, *s;
	register int i;
	int n, k;

	if (!cube)
		setcube();
	setpens(pal);
	memset((char *)&def, 0, sizeof def);
	def.size = sizeof def;
	def.width = w;
	def.format = 'M';
	def.bits_per_color = 8;
	for (; h > 0; h -= n, y += n) {
		n = MAXEL / w;
		if (n > h)
			n = h;
		d = buf;
		for (k = 0; k < n; ++k, pix += bpl)
			for (s = pix, i = w; --i >= 0; )
				*d++ = pens[*s++];
		room(n * w);
		def.length = n * w;
		def.height = n;
		DrawAt(y * V_TPP, x * H_TPP);
		DrawImage(&def, buf, (char *)0, "!", (char *)0);
	}
}

/* the server says EXPOSED (code S) for the rows it could not move */
int g_copy(x, y, w, h, dy)
int x, y, w, h, dy;
{
	g_flush();
	return ShiftArea(y * V_TPP, x * H_TPP, h * V_TPP, w * H_TPP, dy * V_TPP,
		0) != 0;
}

static int button(code)
int code;
{
	return code == 'M' ? 3 : code == 'A' ? 2 : 1;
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
	switch (k) {
	case (int)0xffa1:
		return scrl(e, -1, S_STEP);
	case (int)0xffa9:
		return scrl(e, 1, S_STEP);
	case (int)0xffa2:
		return scrl(e, -1, S_PAGE);
	case (int)0xffaa:
		return scrl(e, 1, S_PAGE);
	case (int)0xffa0:		/* Home */
		return scrl(e, 0, S_TO);
	case (int)0xffa8:		/* End */
		return scrl(e, 0x7fff, S_TO);
	case 0177:			/* the Backspace key */
	case (int)0xffa4:		/* the left arrow */
		k = '\b';
		break;
	case (int)0xffac:		/* Delete */
		k = 0177;
		break;
	}
	if (k < 0 || k > 0377)
		return 0;
	e->type = E_KEY;
	e->key = k;
	return 1;
}

/* the server's event m, as Archaic's: 0 if it is none for it */
static int give(e, m)
Event *e;
EVENT_MSG *m;
{
	int code = m->hdr.code;

	e->x = (unsigned)m->hdr.col / H_TPP;
	e->y = (unsigned)m->hdr.row / V_TPP;
	switch (action(m)) {
	case QUIT:
	case CLOSED:
	case TERMINATED:
		e->type = E_QUIT;
		return 1;
	case CLICK:
		e->type = E_DOWN;
		e->key = button(code);
		return 1;
	case RELEASE:
		e->type = E_UP;
		e->key = button(code);
		return 1;
	case CURSOR:
		e->type = E_MOVE;
		e->key = 0;
		return 1;
	case TYPED:
		return key(e, code);
	case RESIZED:
		if (code == 'I' || !pane())
			return 0;
		e->type = E_SIZE;
		e->w = ww;
		e->h = wh;
		return 1;
	case EXPOSED:
		e->type = E_EXPOSE;
		e->x = e->y = 0;
		e->w = ww;
		e->h = wh;
		return 1;
	}
	return 0;
}

int g_event(e, wait)
Event *e;
int wait;
{
	int i, n;

	g_flush();
	e->type = E_NONE;
	for (i = 0; ; ) {
		if (Exc_pending[0] & BREAKS) {
			e->type = E_QUIT;
			return 1;
		}
		if (!EventWaiting()) {
			if (!wait || (wait != 1 && ++i > 2))
				return 0;
			delay(1);	/* GetEvent alone sees no break */
			continue;
		}
		n = GetEvent(0, msg, sizeof msg);
		if (n && give(e, (EVENT_MSG *)msg))
			return 1;
	}
}
