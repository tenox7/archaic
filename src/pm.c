/* pm.c - Archaic's display for OS/2 Presentation Manager: OS/2 Warp for
 * the PowerPC (32 bits, the MetaWare High C cross compiler of IBM's SDK).
 *
 * A standard window with PM's own scroll bar (FCF_VERTSCROLL, g_bar 0),
 * drawn with a micro presentation space of the window's own, in pels.
 * PM counts y up from the bottom of the window: each call turns
 * Archaic's y (down from the top) around. The font: the presentation
 * space's default, the system proportional font. Pictures go to the
 * screen as bitmaps (GpiDrawBits), a row at a time (see put), each 4
 * bytes long: 1 bit for black and white, 8 bits with the picture's
 * colors, which PM puts on the screen's nearest ones.
 *
 * The scroll bar: as in ntwin.c, its WM_VSCROLL calls ui_poll(), so the
 * page moves while its box is dragged, also if PM runs a loop of its
 * own meanwhile.
 *
 * The program is a PM program (WINDOWAPI in archaic.def): -t, -v and
 * --help write to a file or a pipe (archaic -t URL > out.txt).
 */
#define INCL_WIN
#define INCL_GPI
#define INCL_DEV
#define INCL_DOS
#include <os2.h>
#include "archaic.h"
#include <stdlib.h>

#define QN 128			/* events not given yet */
#define SKMAX 30000L		/* a scroll bar takes 16 bits */
#define TID_WAIT 1		/* the timer of g_event's wait of 1/10 s */

static Event q[QN];
static int qn, qi;		/* events in q, the first one */
static HAB hab;
static HMQ hmq;
static HWND frame, hw, sb;	/* the frame, its client, the scroll bar */
static HDC hdc;
static HPS hps;			/* a micro PS of the client's own */
static int ww, wh;		/* the client: the window's inside */
static int fh, fa;		/* the font's height and ascent */
static LONG cwid[256];		/* the width of each character */
static int btn;			/* mouse buttons down */
static int inpoll;		/* the scroll bar's WM_VSCROLL calls ui_poll */
static int polled;		/*  and it did: g_event goes back to main.c */
static int trk;			/* the scroll bar's box is dragged */
static int tout;		/* g_event's 1/10 s are over */
static long sk = 1, smax, spos = -1;	/* g_sbar: pos / sk on the bar */
static long lpos, lvis;		/* the page's place, as g_sbar had it last */
static int son = -1;		/* the bar is on (1) or not (0) */
static LONG ncolors;

int g_bar = 0;

static void push(t, x, y, w, h, k)
int t, x, y, w, h, k;
{
	Event *e;

	/* a button held down: only the last place counts */
	if (t == E_MOVE && qn > 0 && q[(qi + qn - 1) % QN].type == E_MOVE)
		e = &q[(qi + qn - 1) % QN];
	else if (qn < QN)
		e = &q[(qi + qn++) % QN];
	else
		return;
	e->type = t;
	e->x = x;
	e->y = y;
	e->w = w;
	e->h = h;
	e->key = k;
}

static void scrl(y, unit)
int y, unit;
{
	push(E_SCROLL, 0, y, 0, 0, unit);
}

/* Archaic's x, y, w, h as a PM rectangle (up from the bottom) */
static void rect(r, x, y, w, h)
RECTL *r;
int x, y, w, h;
{
	r->xLeft = x;
	r->xRight = x + w;
	r->yBottom = wh - y - h;
	r->yTop = wh - y;
}

/* the scroll bar: a step, a page, a place */
static void vscroll(code, pos)
int code, pos;
{
	long v;
	int s;

	switch (code) {
	case SB_LINEUP:
		scrl(-1, S_STEP);
		break;
	case SB_LINEDOWN:
		scrl(1, S_STEP);
		break;
	case SB_PAGEUP:
		scrl(-1, S_PAGE);
		break;
	case SB_PAGEDOWN:
		scrl(1, S_PAGE);
		break;
	case SB_SLIDERTRACK:
	case SB_SLIDERPOSITION:
		trk = code == SB_SLIDERTRACK;
		v = (long)pos * sk;
		if (v > smax)
			v = smax;
		scrl((int)v, S_TO);
		if (!trk)
			spos = -1;	/* g_sbar puts the box there */
		break;
	case SB_ENDSCROLL:
		trk = 0;
		spos = -1;
		break;
	}
	/* while the bar is held, the page moves now. stop is put aside for
	 * this call: see ntwin.c (live updates set it at the first step) */
	if (!inpoll) {
		s = stop;
		stop = 0;
		inpoll = 1;
		ui_poll();
		inpoll = 0;
		polled = 1;
		if (s)
			stop = 1;
	}
	if (code == SB_ENDSCROLL || code == SB_SLIDERPOSITION)
		g_sbar(lpos, smax, lvis);	/* the box where the page is */
}

/* the mouse button b went down (d 1) or up, at PM's x, y */
static void mouse(b, d, mp)
int b, d;
MPARAM mp;
{
	int x = (SHORT)SHORT1FROMMP(mp), y = wh - 1 - (SHORT)SHORT2FROMMP(mp);

	if (d) {
		if (!btn)
			WinSetCapture(HWND_DESKTOP, hw);
		btn |= 1 << b;
		WinSetFocus(HWND_DESKTOP, hw);
	} else {
		btn &= ~(1 << b);
		if (!btn)
			WinSetCapture(HWND_DESKTOP, NULLHANDLE);
	}
	push(d ? E_DOWN : E_UP, x, y, 0, 0, b);
}

/* a key: 1 if it was one of ours */
static int key(fs, ch, vk)
int fs, ch, vk;
{
	if (fs & KC_KEYUP)
		return 0;
	if (fs & KC_VIRTUALKEY) {
		switch (vk) {
		case VK_PAGEUP:
			scrl(-1, S_PAGE);
			return 1;
		case VK_PAGEDOWN:
			scrl(1, S_PAGE);
			return 1;
		case VK_UP:
			scrl(-1, S_STEP);
			return 1;
		case VK_DOWN:
			scrl(1, S_STEP);
			return 1;
		case VK_HOME:
			scrl(0, S_TO);
			return 1;
		case VK_END:
			scrl(0x7fffffff, S_TO);
			return 1;
		case VK_DELETE:
			push(E_KEY, 0, 0, 0, 0, 0177);
			return 1;
		case VK_BACKSPACE:
			push(E_KEY, 0, 0, 0, 0, 8);
			return 1;
		case VK_ENTER:
		case VK_NEWLINE:
			push(E_KEY, 0, 0, 0, 0, '\r');
			return 1;
		case VK_ESC:
			push(E_KEY, 0, 0, 0, 0, 033);
			return 1;
		case VK_TAB:
			push(E_KEY, 0, 0, 0, 0, '\t');
			return 1;
		}
	}
	ch &= 0377;
	if ((fs & KC_CTRL) && ((ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z'))) {
		push(E_KEY, 0, 0, 0, 0, ch & 037);
		return 1;
	}
	if ((fs & KC_CHAR) && ch) {
		push(E_KEY, 0, 0, 0, 0, ch);
		return 1;
	}
	return 0;
}

static MRESULT EXPENTRY wproc(HWND h, ULONG m, MPARAM mp1, MPARAM mp2)
{
	RECTL r;
	HPS p;
	int w, k;

	switch (m) {
	case WM_PAINT:
		p = WinBeginPaint(h, hps ? hps : NULLHANDLE, &r);
		if (!hps)
			WinFillRect(p, &r, CLR_WHITE);
		WinEndPaint(p);
		if (hps && r.xRight > r.xLeft && r.yTop > r.yBottom)
			push(E_EXPOSE, (int)r.xLeft, wh - (int)r.yTop,
				(int)(r.xRight - r.xLeft), (int)(r.yTop - r.yBottom), 0);
		return 0;
	case WM_ERASEBACKGROUND:
		return (MRESULT)FALSE;	/* main.c draws all of it */
	case WM_SIZE:
		w = (SHORT)SHORT1FROMMP(mp2);
		k = (SHORT)SHORT2FROMMP(mp2);
		if (w > 0 && k > 0 && (w != ww || k != wh)) {
			ww = w;
			wh = k;
			push(E_SIZE, 0, 0, ww, wh, 0);
		}
		return 0;
	case WM_CHAR:
		if (key((int)SHORT1FROMMP(mp1), (int)SHORT1FROMMP(mp2),
			(int)SHORT2FROMMP(mp2)))
			return (MRESULT)TRUE;
		break;
	case WM_BUTTON1DOWN:
		mouse(1, 1, mp1);
		break;		/* the default activates the window */
	case WM_BUTTON1UP:
		mouse(1, 0, mp1);
		return (MRESULT)TRUE;
	case WM_BUTTON3DOWN:	/* PM's button 3 is the middle one */
		mouse(2, 1, mp1);
		return (MRESULT)TRUE;
	case WM_BUTTON3UP:
		mouse(2, 0, mp1);
		return (MRESULT)TRUE;
	case WM_BUTTON2DOWN:	/* and 2 the right one */
		mouse(3, 1, mp1);
		return (MRESULT)TRUE;
	case WM_BUTTON2UP:
		mouse(3, 0, mp1);
		return (MRESULT)TRUE;
	case WM_MOUSEMOVE:
		if (btn)
			push(E_MOVE, (SHORT)SHORT1FROMMP(mp1),
				wh - 1 - (SHORT)SHORT2FROMMP(mp1), 0, 0, 0);
		break;		/* the default sets the pointer */
	case WM_VSCROLL:
		vscroll((int)SHORT2FROMMP(mp2), (int)(SHORT)SHORT1FROMMP(mp2));
		return 0;
	case WM_TIMER:
		if (SHORT1FROMMP(mp1) == TID_WAIT) {
			tout = 1;
			return 0;
		}
		break;
	case WM_CLOSE:
		push(E_QUIT, 0, 0, 0, 0, 0);
		return 0;
	}
	return WinDefWindowProc(h, m, mp1, mp2);
}

/* =WxH+X+Y: as fb_geom in fb.c. 1 size, 2 place, 4 X from the right,
 * 8 Y from the bottom */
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

static int geom(g, w, h, x, y)
char *g;
int *w, *h, *x, *y;
{
	int f = 0, neg;

	if (!g)
		return 0;
	if (*g == '=')
		++g;
	if (*g >= '0' && *g <= '9') {
		g = num(g, w);
		if (*g == 'x' || *g == 'X') {
			g = num(g + 1, h);
			f |= 1;
		}
	}
	if (*g == '+' || *g == '-') {
		neg = *g == '-';
		g = num(g + 1, x);
		if (neg)
			f |= 4;
		if (*g == '+' || *g == '-') {
			if (*g == '-')
				f |= 8;
			g = num(g + 1, y);
			f |= 2;
		}
	}
	return f;
}

/* The window: =WxH is its inside, with the scroll bar. With no size:
 * 800 x 600, less on a smaller screen (9/10 of it at most). */
int g_open(gs, w, h)
char *gs;
int *w, *h;
{
	static FONTMETRICS fm;
	static ULONG fl = FCF_TITLEBAR | FCF_SYSMENU | FCF_SIZEBORDER |
		FCF_MINMAX | FCF_VERTSCROLL | FCF_TASKLIST | FCF_NOBYTEALIGN;
	SIZEL sz;
	RECTL r;
	int f, gw = 800, gh = 600, x = 0, y = 0, sw, sh, ow, oh, px, py, sbw;

	hab = WinInitialize(0);
	if (!hab)
		return -1;
	hmq = WinCreateMsgQueue(hab, 0);
	if (!hmq)
		return -1;
	if (!WinRegisterClass(hab, (PSZ)"Archaic", (PFNWP)wproc, 0L, 0))
		return -1;
	frame = WinCreateStdWindow(HWND_DESKTOP, 0L, &fl, (PSZ)"Archaic",
		(PSZ)"Archaic", 0L, NULLHANDLE, 0, &hw);
	if (!frame || !hw)
		return -1;
	sb = WinWindowFromID(frame, FID_VERTSCROLL);
	sbw = (int)WinQuerySysValue(HWND_DESKTOP, SV_CXVSCROLL);
	sw = (int)WinQuerySysValue(HWND_DESKTOP, SV_CXSCREEN);
	sh = (int)WinQuerySysValue(HWND_DESKTOP, SV_CYSCREEN);
	f = geom(gs, &gw, &gh, &x, &y);
	if (gw < 200)
		gw = 200;
	if (gh < 100)
		gh = 100;
	r.xLeft = r.yBottom = 0;
	r.xRight = gw - sbw;	/* the client is the inside less the bar */
	r.yTop = gh;
	WinCalcFrameRect(frame, &r, FALSE);
	ow = (int)(r.xRight - r.xLeft);
	oh = (int)(r.yTop - r.yBottom);
	if (!(f & 1)) {		/* no size: 9/10 of the screen at most */
		if (ow > sw * 9 / 10)
			ow = sw * 9 / 10;
		if (oh > sh * 9 / 10)
			oh = sh * 9 / 10;
	}
	px = (sw - ow) / 2;
	py = (sh - oh) / 2;	/* from the top */
	if (f & 2) {
		px = f & 4 ? sw - ow - x : x;
		py = f & 8 ? sh - oh - y : y;
	}
	hdc = WinOpenWindowDC(hw);
	sz.cx = sz.cy = 0;
	hps = GpiCreatePS(hab, hdc, &sz, PU_PELS | GPIF_DEFAULT | GPIT_MICRO |
		GPIA_ASSOC);
	if (!hps)
		return -1;
	GpiQueryFontMetrics(hps, (LONG)sizeof fm, &fm);
	fh = (int)fm.lMaxBaselineExt;
	fa = (int)fm.lMaxAscender;
	if (!GpiQueryWidthTable(hps, 0L, 256L, cwid))
		for (f = 0; f < 256; ++f)
			cwid[f] = fm.lAveCharWidth;
	DevQueryCaps(hdc, CAPS_COLORS, 1L, &ncolors);
	g_sbar(0L, 0L, 0L);
	WinSetWindowPos(frame, HWND_TOP, px, sh - oh - py, ow, oh,
		SWP_SIZE | SWP_MOVE | SWP_SHOW | SWP_ACTIVATE | SWP_ZORDER);
	WinQueryWindowRect(hw, &r);
	ww = (int)(r.xRight - r.xLeft);
	wh = (int)(r.yTop - r.yBottom);
	*w = ww;
	*h = wh;
	return 0;
}

void g_close()
{
	if (hps)
		GpiDestroyPS(hps);
	hps = NULLHANDLE;
	if (frame)
		WinDestroyWindow(frame);
	frame = NULLHANDLE;
	if (hmq)
		WinDestroyMsgQueue(hmq);
	hmq = NULLHANDLE;
	if (hab)
		WinTerminate(hab);
	hab = NULLHANDLE;
}

void g_title(s)
char *s;
{
	WinSetWindowText(frame, (PSZ)s);
}

void g_fill(x, y, w, h, c)
int x, y, w, h, c;
{
	RECTL r;

	if (w <= 0 || h <= 0)
		return;
	rect(&r, x, y, w, h);
	WinFillRect(hps, &r, c ? CLR_BLACK : CLR_WHITE);
}

void g_invert(x, y, w, h)
int x, y, w, h;
{
	RECTL r;

	if (w <= 0 || h <= 0)
		return;
	rect(&r, x, y, w, h);
	WinInvertRect(hps, &r);
}

int g_textw(s, n)
char *s;
int n;
{
	int w = 0;

	while (n-- > 0)
		w += (int)cwid[*s++ & 0377];
	return w;
}

/* the text's box gets its background, then the letters */
void g_text(x, y, s, n, inv)
int x, y, n, inv;
char *s;
{
	POINTL p;

	if (n <= 0)
		return;
	g_fill(x, y, g_textw(s, n), fh, inv);
	GpiSetColor(hps, inv ? CLR_WHITE : CLR_BLACK);
	GpiSetBackMix(hps, BM_LEAVEALONE);
	p.x = x;
	p.y = wh - y - fa;
	GpiCharStringAt(hps, &p, (LONG)n, (PCH)s);
}

void g_font(height, base)
int *height, *base;
{
	*height = fh;
	*base = fa;
}

/* A bitmap of w x h pixels, bits a pixel: rows of 4 bytes each (bpl),
 * from the bottom up */
static struct {
	BITMAPINFOHEADER2 h;
	RGB2 c[256];
} bi;
static unsigned char *dib;
static long ndib;

static unsigned char *mkdib(w, h, bits, dbpl)
int w, h, bits, *dbpl;
{
	long n;

	*dbpl = ((w * bits + 31) >> 5) << 2;
	n = (long)*dbpl * h;
	if (n > ndib) {
		if (dib)
			free(dib);
		dib = (unsigned char *)malloc((size_t)n);
		ndib = dib ? n : 0;
		if (!dib)
			return 0;
	}
	bi.h.cbFix = sizeof bi.h;
	bi.h.cx = w;
	bi.h.cy = h;
	bi.h.cPlanes = 1;
	bi.h.cBitCount = bits;
	bi.h.ulCompression = BCA_UNCOMP;
	bi.h.cclrUsed = 0;
	return dib;
}

/* a row at a time, and the target's corners are both in it (the
 * source's top right one is not). With one call for the picture and
 * x + w, wh - y, PM made it a pixel wider and higher (a column and a
 * row of it twice): a live update's part did not fit the picture
 * around it. With the right corners, a picture of more rows than one
 * came out top down on OS/2 for PowerPC */
static void put(x, y, w, h, s, bpl, n)
int x, y, w, h, bpl, n;
unsigned char *s;
{
	static POINTL pt[4];
	int j, i;

	pt[0].x = x;
	pt[1].x = x + w - 1;
	pt[2].x = 0;
	pt[2].y = 0;
	pt[3].x = w;
	pt[3].y = 1;
	for (j = 0; j < h; ++j) {
		for (i = 0; i < n; ++i)
			dib[i] = s[i];
		s += bpl;
		pt[0].y = pt[1].y = wh - y - j - 1;
		GpiDrawBits(hps, (PVOID)dib, (PBITMAPINFO2)&bi, 4L, pt,
			ROP_SRCCOPY, BBO_IGNORE);
	}
}

static void rgb(i, r, g, b)
int i, r, g, b;
{
	bi.c[i].bRed = (BYTE)r;
	bi.c[i].bGreen = (BYTE)g;
	bi.c[i].bBlue = (BYTE)b;
	bi.c[i].fcOptions = 0;
}

/* rows of 1-bit pixels, 1 black, high bit left */
void g_bits(x, y, w, h, bits, bpl)
int x, y, w, h, bpl;
unsigned char *bits;
{
	int db;

	if (w <= 0 || h <= 0 || !mkdib(w, 1, 1, &db))
		return;
	rgb(0, 255, 255, 255);
	rgb(1, 0, 0, 0);
	put(x, y, w, h, bits, bpl, (w + 7) >> 3);
}

/* how many colors the screen shows */
long g_colors()
{
	if (ncolors <= 2)
		return 2L;
	return ncolors >= 1L << 24 ? 1L << 24 : (long)ncolors;
}

/* rows of 8-bit color numbers; pal: the red, green, blue of each */
void g_pix(x, y, w, h, pix, bpl, pal)
int x, y, w, h, bpl;
unsigned char *pix, *pal;
{
	int db, i;

	if (w <= 0 || h <= 0 || !mkdib(w, 1, 8, &db))
		return;
	for (i = 0; i < 256; ++i)
		rgb(i, pal[3 * i], pal[3 * i + 1], pal[3 * i + 2]);
	put(x, y, w, h, pix, bpl, w);
}

/* a scroll: the pixels move. 0 if a part of them was not there
 * (covered, or not drawn yet): main.c then draws all of it */
int g_copy(x, y, w, h, dy)
int x, y, w, h, dy;
{
	RECTL rs, rc, ru, rv;
	int i;

	if (WinQueryUpdateRect(hw, (PRECTL)0))
		return 0;
	for (i = 0; i < qn; ++i)
		if (q[(qi + i) % QN].type == E_EXPOSE)
			return 0;
	rect(&rs, x, y, w, h);
	/* the clip: where the part is and where it goes */
	if (dy < 0) {
		rect(&rc, x, y + dy, w, h - dy);
		rect(&rv, x, y + h + dy, w, -dy);	/* the rows that come in */
	} else {
		rect(&rc, x, y, w, h + dy);
		rect(&rv, x, y, w, dy);
	}
	ru.xLeft = ru.xRight = ru.yBottom = ru.yTop = 0;
	WinScrollWindow(hw, 0L, (LONG)-dy, &rs, &rc, NULLHANDLE, &ru, 0);
	if (ru.xRight <= ru.xLeft || ru.yTop <= ru.yBottom)
		return 1;
	return ru.xLeft >= rv.xLeft && ru.xRight <= rv.xRight &&
		ru.yBottom >= rv.yBottom && ru.yTop <= rv.yTop;
}

void g_flush()
{
}

int g_fd()
{
	return -1;
}

/* a clock in milliseconds (for the spinner) */
long g_ms()
{
	return (long)(WinGetCurrentTime(hab) & 0x3fffffffL);
}

/* The page's place, on the scroll bar. It takes 16 bits: on a long page
 * a step of the bar is sk pixels */
void g_sbar(pos, max, vis)
long pos, max, vis;
{
	int on = max > 0;

	if (!sb)
		return;
	lpos = pos;
	lvis = vis;
	if (on != son) {
		son = on;
		WinEnableWindow(sb, on ? TRUE : FALSE);
	}
	if (!on) {
		smax = 0;
		WinSendMsg(sb, SBM_SETSCROLLBAR, MPFROMSHORT(0), MPFROM2SHORT(0, 0));
		spos = -1;
		return;
	}
	if (max != smax) {
		smax = max;
		sk = max > SKMAX ? (max + SKMAX - 1) / SKMAX : 1;
		spos = -1;
	}
	if (!trk && pos / sk != spos) {	/* not while its box is dragged */
		spos = pos / sk;
		WinSendMsg(sb, SBM_SETSCROLLBAR, MPFROMSHORT((USHORT)spos),
			MPFROM2SHORT(0, (USHORT)(max / sk)));
		if (vis > 0)
			WinSendMsg(sb, SBM_SETTHUMBSIZE,
				MPFROM2SHORT((USHORT)(vis / sk), (USHORT)((max + vis) / sk)),
				(MPARAM)0);
	}
}

int g_event(e, wait)
Event *e;
int wait;
{
	QMSG m;
	int t = 0;

	for (;;) {
		if (qn > 0) {
			*e = q[qi];
			qi = (qi + 1) % QN;
			--qn;
			if (t)
				WinStopTimer(hab, hw, TID_WAIT);
			return 1;
		}
		/* in the scroll bar's loop: its messages are its own */
		if (inpoll)
			return 0;
		if (WinPeekMsg(hab, &m, NULLHANDLE, 0L, 0L, PM_REMOVE)) {
			if (m.msg == WM_QUIT)
				push(E_QUIT, 0, 0, 0, 0, 0);
			else
				WinDispatchMsg(hab, &m);
			/* the scroll bar moved the page: main.c now gets
			 * the slices that it needs */
			if (polled && !qn) {
				polled = 0;
				if (t)
					WinStopTimer(hab, hw, TID_WAIT);
				return 0;
			}
			polled = 0;
			if (tout) {
				tout = 0;
				WinStopTimer(hab, hw, TID_WAIT);
				if (!qn)
					return 0;
			}
			continue;
		}
		if (!wait)
			return 0;
		if (wait == 2 && !t) {	/* 1/10 s at most */
			tout = 0;
			WinStartTimer(hab, hw, TID_WAIT, 100L);
			t = 1;
		}
		WinWaitMsg(hab, 0L, 0L);
	}
}
