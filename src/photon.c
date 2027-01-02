/* photon.c - Archaic's display for Photon 1.14 on QNX 4: a PtWindow with
 * a PtRaw widget that shows fb.c's screen in memory. g_flush draws the
 * part that changed right on the window's region, and the raw widget's
 * draw function the parts that Photon asks for again (uncovered, moved):
 * both with PgDrawImage, as 32-bit pixels (Pg_IMAGE_DIRECT_8888: the
 * same as fb's 0xRRGGBB). PtFlush does not draw a damaged widget: a
 * damage would wait for the next Photon event. Photon makes the colors
 * of the screen from the pixels: millions of colors.
 *
 * Mouse: the left, middle and right buttons (Photon's SELECT, ADJUST and
 * MENU), and moves with a button down. Keys: the characters, Return,
 * Backspace, Tab, Esc, Delete and Ctrl+letter; Page Up and Page Down
 * scroll a window, the up and down arrows a step, Home and End to the
 * top and the end. Photon has
 * scroll bars, but Archaic draws its own (g_bar). The window's title is
 * the page's (UTF-8). Close in the window's menu quits.
 *
 * The events: Photon triggers the process' proxy when one comes
 * (PhEventArm). g_event receives it (Creceive, or Receive to wait), gets
 * the event (PhEventRead) and gives it to the widget library
 * (PtEventHandler), whose handlers put Archaic's events in a queue of
 * their own. Photon has no file to wait on: g_fd() is -1, and a wait of
 * at most 1/10 s looks every 10 ms.
 */
#include "fb.h"
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#ifndef __QNXNTO__
#include <sys/kernel.h>		/* QNX 4: Receive, Creceive, Reply */
#endif
#include <Pt.h>

static PtWidget_t *win, *raw;
static char *ebuf;		/* Photon's event */
static unsigned esize;
static int quit;
static int again;		/* draw the whole window again */

#define NQ 64
static Event q[NQ];		/* Archaic's events, from the handlers */
static int qh, qt;		/* the next to give, the next free */

int g_bar = 1;

void g_sbar(pos, max, vis)
long pos, max, vis;
{
}

static Event *put(t, x, y, k)
int t, x, y, k;
{
	Event *e;
	int n = (qt + 1) % NQ;

	if (t == E_MOVE && qt != qh) {	/* only the last place of a move */
		e = &q[(qt + NQ - 1) % NQ];
		if (e->type == E_MOVE) {
			e->x = x;
			e->y = y;
			return e;
		}
	}
	if (n == qh)		/* full */
		return 0;
	e = &q[qt];
	e->type = t;
	e->x = x;
	e->y = y;
	e->w = e->h = 0;
	e->key = k;
	qt = n;
	return e;
}

/* fb's x0..x1-1, y0..y1-1 on the screen, at the canvas' corner ox, oy.
 * Photon draws nothing of an image with rows of 4 KB or more (1024
 * pixels; 1000 work), so the pixels go through buf: pieces at most 500
 * pixels wide, 16 KB in all. A row of pixels and Photon's own state must
 * go in its draw buffer of 4 KB: with a wider row QNX 6.0's PgDrawImage
 * flushes and tries again without end.
 * shown is what the screen has. Without all only the pixels that differ
 * go, 8 rows at a time: a whole window takes up to 0.4 s (QNX 6.0, 6.2),
 * and fb.c's one rectangle is the window when two far corners change (the
 * wheel in the status line and the address box). */
#define PHW 500
#define PHH 8
static unsigned int buf[PHW * PHH];
static unsigned int *shown;
static int showw, showh;

static void blit(ox, oy, x0, y0, x1, y1, all)
int ox, oy, x0, y0, x1, y1, all;
{
	PhPoint_t p;
	PhDim_t d;
	unsigned int *a, *b;
	int x, y, i, l, r;
	long n;

	if (x0 < 0)
		x0 = 0;
	if (y0 < 0)
		y0 = 0;
	if (x1 > fbw)
		x1 = fbw;
	if (y1 > fbh)
		y1 = fbh;
	if (x0 >= x1 || y0 >= y1)
		return;
	if (!shown || showw != fbw || showh != fbh) {
		if (shown)
			free(shown);
		showw = fbw;
		showh = fbh;
		n = (long)fbw * fbh;
		if ((shown = (unsigned int *)malloc(n * 4)) != NULL)
			while (--n >= 0)
				shown[n] = ~fb[n];	/* not there yet */
	}
	for (y = y0; y < y1; y += PHH) {
		d.h = y + PHH > y1 ? y1 - y : PHH;
		l = x0;
		r = x1;
		if (!all && shown) {
			l = x1;
			r = x0;
			for (i = 0; i < d.h; ++i) {
				a = fb + (long)(y + i) * fbw;
				b = shown + (long)(y + i) * fbw;
				if (memcmp(a + x0, b + x0, (x1 - x0) * 4) == 0)
					continue;
				for (x = x0; x < l && a[x] == b[x]; ++x)
					;
				l = x;
				for (x = x1; x > r && a[x - 1] == b[x - 1]; --x)
					;
				r = x;
			}
		}
		for (x = l; x < r; x += PHW) {
			d.w = r - x > PHW ? PHW : r - x;
			p.x = ox + x;
			p.y = oy + y;
			for (i = 0; i < d.h; ++i) {
				a = fb + (long)(y + i) * fbw + x;
				memcpy(buf + i * d.w, a, d.w * 4);
				if (shown)
					memcpy(shown + (long)(y + i) * fbw + x,
						a, d.w * 4);
			}
			PgDrawImage(buf, Pg_IMAGE_DIRECT_8888, &p, &d, d.w * 4, 0);
		}
	}
}

/* the raw widget's draw function: the damaged rectangles (the first tile
 * is all of them, if there are more) */
static void draw(PtWidget_t *w, PhTile_t *damage)
{
	PhRect_t c;
	PhTile_t *t;

	PtWidgetCanvas(w, &c);
	for (t = damage->next ? damage->next : damage; t; t = t->next)
		blit(c.ul.x, c.ul.y, t->rect.ul.x - c.ul.x,
			t->rect.ul.y - c.ul.y, t->rect.lr.x - c.ul.x + 1,
			t->rect.lr.y - c.ul.y + 1, 1);
}

static int button(b)
int b;
{
	if (b & Ph_BUTTON_SELECT)
		return 1;
	if (b & Ph_BUTTON_ADJUST)
		return 2;
	if (b & Ph_BUTTON_MENU)
		return 3;
	return 0;
}

static void keyev(k)
PhKeyEvent_t *k;
{
	unsigned long s;

	if (!(k->key_flags & Pk_KF_Key_Down))
		return;
	/* Ctrl+letter: the key's cap. Photon gives it no sym */
	s = k->key_cap;
	if ((k->key_mods & Pk_KM_Ctrl) && (k->key_flags & Pk_KF_Cap_Valid) &&
		s >= 'a' && s <= 'z') {
		put(E_KEY, 0, 0, (int)(s - 'a' + 1));
		return;
	}
	if (!(k->key_flags & Pk_KF_Sym_Valid))
		return;
	s = k->key_sym;
	switch (s) {
	case Pk_Return:
	case Pk_KP_Enter:
		put(E_KEY, 0, 0, '\r');
		return;
	case Pk_BackSpace:
		put(E_KEY, 0, 0, '\b');
		return;
	case Pk_Delete:
		put(E_KEY, 0, 0, 0177);
		return;
	case Pk_Tab:
		put(E_KEY, 0, 0, '\t');
		return;
	case Pk_Escape:
		put(E_KEY, 0, 0, 033);
		return;
	case Pk_Pg_Up:
		put(E_SCROLL, 0, -1, S_PAGE);
		return;
	case Pk_Pg_Down:
		put(E_SCROLL, 0, 1, S_PAGE);
		return;
	case Pk_Up:
		put(E_SCROLL, 0, -1, S_STEP);
		return;
	case Pk_Down:
		put(E_SCROLL, 0, 1, S_STEP);
		return;
	case Pk_Home:
		put(E_SCROLL, 0, 0, S_TO);
		return;
	case Pk_End:			/* the largest: the end */
		put(E_SCROLL, 0, (int)(~(unsigned)0 >> 1), S_TO);
		return;
	}
	if (s >= ' ' && s < 0400 && s != 0177)	/* ISO 8859-1 */
		put(E_KEY, 0, 0, (int)s);
}

/* a part of fb right on the window's region: PtFlush draws no damaged
 * widget */
static void flush(x0, y0, x1, y1, all)
int x0, y0, x1, y1, all;
{
	PhRect_t c;

	PtWidgetCanvas(raw, &c);
	PgSetRegion(PtWidgetRid(win));
	blit(c.ul.x, c.ul.y, x0, y0, x1, y1, all);
}

/* the raw widget's events: buttons, moves with a button down, keys */
static int rawev(PtWidget_t *w, void *data, PtCallbackInfo_t *cb)
{
	PhEvent_t *ev = cb->event;
	PhPointerEvent_t *p;
	PhRect_t *r, c;
	int b;

	if (ev->type == Ph_EV_KEY) {
		keyev((PhKeyEvent_t *)PhGetData(ev));
		return Pt_CONTINUE;
	}
	p = (PhPointerEvent_t *)PhGetData(ev);
	r = PhGetRects(ev);
	PtWidgetCanvas(w, &c);
	switch (ev->type) {
	case Ph_EV_BUT_PRESS:
		if ((b = button(p->buttons)) != 0)
			put(E_DOWN, r->ul.x - c.ul.x, r->ul.y - c.ul.y, b);
		break;
	case Ph_EV_BUT_RELEASE:		/* not a phantom or the end of a click */
		if (ev->subtype == Ph_EV_RELEASE_REAL &&
			(b = button(p->buttons)) != 0)
			put(E_UP, r->ul.x - c.ul.x, r->ul.y - c.ul.y, b);
		break;
	case Ph_EV_PTR_MOTION_BUTTON:
		put(E_MOVE, r->ul.x - c.ul.x, r->ul.y - c.ul.y, 0);
		break;
	}
	return Pt_CONTINUE;
}

/* a new size of the window (the raw widget follows it by its anchors) */
static int resized(PtWidget_t *w, void *data, PtCallbackInfo_t *cb)
{
	PtContainerCallback_t *c = (PtContainerCallback_t *)cb->cbdata;
	PhDim_t d;
	Event *e;

	d.w = c->new_size.lr.x - c->new_size.ul.x + 1;
	d.h = c->new_size.lr.y - c->new_size.ul.y + 1;
	if (d.w < 1 || d.h < 1 || (d.w == fbw && d.h == fbh))
		return Pt_CONTINUE;
	if (fb_size(d.w, d.h) < 0) {
		quit = 1;
		return Pt_CONTINUE;
	}
	again = 1;
	if ((e = put(E_SIZE, 0, 0, 0)) != 0) {
		e->w = d.w;
		e->h = d.h;
	}
	return Pt_CONTINUE;
}

/* the window manager: Close in the window's menu */
static int wmev(PtWidget_t *w, void *data, PtCallbackInfo_t *cb)
{
	PhWindowEvent_t *we = (PhWindowEvent_t *)cb->cbdata;

	if (we->event_f == Ph_WM_CLOSE)
		quit = 1;
	return Pt_CONTINUE;
}

int g_open(geom, w, h)
char *geom;
int *w, *h;
{
	PtArg_t a[10];
	PhDim_t d;
	PhPoint_t p;
	int gw = 800, gh = 600, x = 0, y = 0, f, n = 0;

	if (PtInit(NULL) < 0)
		return -1;
	f = fb_geom(geom, &gw, &gh, &x, &y);
	if (gw < 200)
		gw = 200;
	if (gh < 100)
		gh = 100;
	d.w = gw;
	d.h = gh;
	PtSetArg(&a[n++], Pt_ARG_DIM, &d, 0);
	if (f & 2) {
		p.x = x;
		p.y = y;
		PtSetArg(&a[n++], Pt_ARG_POS, &p, 0);
	}
	PtSetArg(&a[n++], Pt_ARG_WINDOW_TITLE, "Archaic", 0);
	PtSetArg(&a[n++], Pt_ARG_WINDOW_NOTIFY_FLAGS, Ph_WM_CLOSE, Ph_WM_CLOSE);
	PtSetArg(&a[n++], Pt_ARG_WINDOW_MANAGED_FLAGS, 0, Ph_WM_CLOSE);
	/* not as big as the raw widget: the window can get smaller */
	PtSetArg(&a[n++], Pt_ARG_RESIZE_FLAGS, 0, Pt_RESIZE_X_BITS | Pt_RESIZE_Y_BITS);
	if ((win = PtCreateWidget(PtWindow, NULL, n, a)) == NULL)
		return -1;
	n = 0;
	p.x = p.y = 0;
	PtSetArg(&a[n++], Pt_ARG_POS, &p, 0);
	PtSetArg(&a[n++], Pt_ARG_DIM, &d, 0);
	PtSetArg(&a[n++], Pt_ARG_BORDER_WIDTH, 0, 0);
	PtSetArg(&a[n++], Pt_ARG_MARGIN_WIDTH, 0, 0);
	PtSetArg(&a[n++], Pt_ARG_MARGIN_HEIGHT, 0, 0);
	PtSetArg(&a[n++], Pt_ARG_FLAGS, Pt_GETS_FOCUS, Pt_GETS_FOCUS);
	PtSetArg(&a[n++], Pt_ARG_RAW_DRAW_F, draw, 0);
	PtSetArg(&a[n++], Pt_ARG_ANCHOR_FLAGS, Pt_LEFT_ANCHORED_LEFT |
		Pt_RIGHT_ANCHORED_RIGHT | Pt_TOP_ANCHORED_TOP |
		Pt_BOTTOM_ANCHORED_BOTTOM, ~0);
	if ((raw = PtCreateWidget(PtRaw, win, n, a)) == NULL)
		return -1;
	PtAddEventHandler(raw, Ph_EV_KEY | Ph_EV_BUT_PRESS | Ph_EV_BUT_RELEASE
		| Ph_EV_PTR_MOTION_BUTTON, rawev, NULL);
	PtAddCallback(win, Pt_CB_RESIZE, resized, NULL);
	PtAddCallback(win, Pt_CB_WINDOW, wmev, NULL);
	if (fb_size(gw, gh) < 0)
		return -1;
	PtRealizeWidget(win);
	PtContainerGiveFocus(raw, NULL);
	esize = sizeof(PhEvent_t) + 4096;
	if ((ebuf = malloc(esize)) == NULL)
		return -1;
	*w = gw;
	*h = gh;
	return 0;
}

long g_colors()
{
	return 1L << 24;	/* Photon makes the screen's colors */
}

void g_close()
{
	if (win)
		PtDestroyWidget(win);
	win = raw = NULL;
	PtFlush();
}

/* the title is ISO 8859-1, Photon's text UTF-8 */
void g_title(s)
char *s;
{
	static char t[400];
	PtArg_t a;
	int c, n = 0;

	if (!win)
		return;
	for (; *s && n < (int)sizeof t - 3; ++s) {
		c = *s & 0377;
		if (c < 0200)
			t[n++] = c;
		else {
			t[n++] = 0300 | c >> 6;
			t[n++] = 0200 | (c & 077);
		}
	}
	t[n] = 0;
	PtSetArg(&a, Pt_ARG_WINDOW_TITLE, t, 0);
	PtSetResources(win, 1, &a);
	PtFlush();
}

void g_flush()
{
	if (raw && fbx0 < fbx1) {
		flush(fbx0, fby0, fbx1, fby1, 0);
		fb_done();
	}
	PgFlush();
}

int g_fd()
{
	return -1;
}

/* a clock in milliseconds (for the spinner) */
long g_ms()
{
	struct timespec ts;

	clock_gettime(CLOCK_REALTIME, &ts);
	return (long)((ts.tv_sec * 1000L + ts.tv_nsec / 1000000L) & 0x3fffffffL);
}

/* Photon's event for the widget library. One of the window manager (the
 * window opens, gets the keyboard, comes back): all is drawn again */
static void handle()
{
	if (((PhEvent_t *)ebuf)->type == Ph_EV_WM)
		again = 1;
	PtEventHandler((PhEvent_t *)ebuf);
}

/* one of Photon's events to the widget library: 1 one went, 0 none,
 * -1 Photon is gone. Photon triggers the process' proxy when an event
 * comes, if PhEventArm asked for that; PhEventRead then gets the event.
 * (PhEventPeek arms nothing: while Archaic only looked, no event came.)
 * A message that is not Photon's gets an empty reply. */
#ifdef __QNXNTO__
static int photon(block)
int block;
{
	int r;

	for (;;) {
		r = block ? PhEventNext(ebuf, esize) : PhEventPeek(ebuf, esize);
		if (r == Ph_EVENT_MSG) {
			handle();
			return 1;
		}
		if (r != Ph_RESIZE_MSG)
			return r < 0 ? -1 : 0;
		esize = PhGetMsgSize((PhEvent_t *)ebuf);
		if ((ebuf = realloc(ebuf, esize)) == NULL)
			return -1;
	}
}
#else
static int photon(block)
int block;
{
	pid_t pid;
	int r;

	for (;;) {
		PhEventArm();
		pid = block ? Receive(0, ebuf, esize) : Creceive(0, ebuf, esize);
		if (pid == -1)
			return 0;
		r = PhEventRead(pid, ebuf, esize);
		if (r == Ph_EVENT_MSG) {
			handle();
			return 1;
		}
		if (r == Ph_RESIZE_MSG) {	/* the event waits in Photon */
			esize = PhGetMsgSize((PhEvent_t *)ebuf);
			if ((ebuf = realloc(ebuf, esize)) == NULL)
				return -1;
			continue;
		}
		if (r < 0)
			return -1;
		Reply(pid, 0, 0);
	}
}
#endif

int g_event(e, wait)
Event *e;
int wait;
{
	int i, r;

	for (i = 0;; ++i) {
		if (qh != qt) {
			e->type = q[qh].type;
			e->x = q[qh].x;
			e->y = q[qh].y;
			e->w = q[qh].w;
			e->h = q[qh].h;
			e->key = q[qh].key;
			qh = (qh + 1) % NQ;
			return 1;
		}
		if (quit) {
			e->type = E_QUIT;
			return 1;
		}
		r = photon(wait == 1 && i > 0);
		if (r < 0)
			quit = 1;
		if (r)
			continue;
		PtFlush();		/* draws the damaged parts */
		if (again && raw) {
			/* what went while the window still had its old size,
			 * or was not open yet (QNX 6.3 and 6.4 give no
			 * expose then), is lost, but shown has it */
			again = 0;
			flush(0, 0, fbw, fbh, 1);
			PgFlush();
		}
		if (qh != qt)
			continue;
		if (!wait || (wait == 2 && i > 10))
			return 0;
		if (wait == 2)
			delay(10);
	}
}
