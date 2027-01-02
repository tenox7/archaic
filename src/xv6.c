/* xv6.c - Archaic's display on xv6 (RISC-V and x86-64), with the screen, keyboard and
 * mouse of the kernel in LEMU's kit (kernel/gfx.c there): one system call,
 * gfx(). Archaic has all of the screen, 1024 x 768 in true color, as
 * fb.c's screen in memory; g_flush copies what changed. At its end the
 * kernel shows xv6's console again.
 * - The pointer: this file draws it, into a copy of the pixels under it.
 * - The keys and the mouse: Linux's event codes, from QEMU's virtio
 *   keyboard and tablet; on x86-64 from the PC's keyboard and QEMU's
 *   vmmouse. Both mice say where the pointer is, so it is where the
 *   computer's own pointer is.
 * - Keys: as sdl.c. Ctrl-Q quits. The arrows, Page Up, Page Down, Home
 *   and End scroll. The US keyboard.
 */
#include "fb.h"
#include <stdlib.h>
#include "kernel/types.h"
#include "kernel/gfx.h"
#include "kernel/keymap.h"

int gfx(int op, void *arg, int n);
int waitio(int fd, int ticks);
long xv6_ms(void);
#define NEV 32
#ifdef __x86_64__
#define SCREEN "-vga std"
#else
#define SCREEN "-device ramfb"
#endif

int g_bar = 1;

static int opened;
static struct gfxevent ev[NEV];
static int nev, iev;
static struct keystate ks;
static int mx, my, mbut;	/* the pointer; the buttons down, a bit each */
static int moved;		/* the pointer moved, since the last event */
static int cx, cy, cur;		/* the pointer on the screen: where, or 0 */

#define PW 12
#define PH 19
static char *arrow[PH] = {	/* X black, . white */
	"X           ",
	"XX          ",
	"X.X         ",
	"X..X        ",
	"X...X       ",
	"X....X      ",
	"X.....X     ",
	"X......X    ",
	"X.......X   ",
	"X........X  ",
	"X.........X ",
	"X......XXXXX",
	"X...X..X    ",
	"X..XX..X    ",
	"X.X  X..X   ",
	"XX   X..X   ",
	"X     X..X  ",
	"      X..X  ",
	"       XX   "
};

/* x, y, w, h of fb to the screen, the part that is on it */
static void blit(x, y, w, h)
int x, y, w, h;
{
	static struct gfxblit b;

	if (x + w > fbw)
		w = fbw - x;
	if (y + h > fbh)
		h = fbh - y;
	if (w <= 0 || h <= 0)
		return;
	b.x = x;
	b.y = y;
	b.w = w;
	b.h = h;
	b.stride = fbw;
	b.pix = fb + (long)y * fbw + x;
	gfx(GFX_BLIT, &b, 0);
}

static void curon()
{
	static unsigned int p[PW * PH];
	static struct gfxblit b;
	int i, j, c;

	cx = mx;
	cy = my;
	b.x = cx;
	b.y = cy;
	b.w = cx + PW > fbw ? fbw - cx : PW;
	b.h = cy + PH > fbh ? fbh - cy : PH;
	b.stride = PW;
	b.pix = p;
	for (j = 0; j < b.h; ++j)
		for (i = 0; i < b.w; ++i) {
			c = arrow[j][i];
			p[j * PW + i] = c == 'X' ? FB_BLACK : c == '.' ? FB_WHITE :
				fb[(long)(cy + j) * fbw + cx + i];
		}
	gfx(GFX_BLIT, &b, 0);
	cur = 1;
}

static void curmove()
{
	if (cur && cx == mx && cy == my)
		return;
	if (cur)
		blit(cx, cy, PW, PH);
	curon();
}

int g_open(geom, w, h)
char *geom;
int *w, *h;
{
	static struct gfxinfo gi;

	if (gfx(GFX_OPEN, &gi, 0) < 0) {
		fprintf(stderr, "archaic: no screen (start QEMU with " SCREEN "), or another program has it\n");
		return -1;
	}
	opened = 1;
	if (fb_size(gi.w, gi.h) < 0) {
		g_close();
		fprintf(stderr, "archaic: no memory\n");
		return -1;
	}
	mx = gi.w / 2;
	my = gi.h / 2;
	*w = gi.w;
	*h = gi.h;
	g_flush();
	return 0;
}

void g_close()
{
	if (opened)
		gfx(GFX_CLOSE, (void *)0, 0);
	opened = 0;
	cur = 0;
}

void g_title(s)
char *s;
{
}

void g_sbar(pos, max, vis)
long pos, max, vis;
{
}

long g_colors()
{
	return 1L << 24;
}

void g_flush()
{
	int over;

	if (fbx0 < fbx1) {
		over = cur && fbx0 < cx + PW && cx < fbx1 && fby0 < cy + PH && cy < fby1;
		blit(fbx0, fby0, fbx1 - fbx0, fby1 - fby0);
		fb_done();
		if (over)
			curon();
	}
	curmove();
}

int g_fd()
{
	return -1;
}

long g_ms()
{
	return xv6_ms() & 0x3fffffffL;
}

static int put(e, type, k)
Event *e;
int type, k;
{
	e->type = type;
	e->x = mx;
	e->y = my;
	e->w = e->h = 0;
	e->key = k;
	return 1;
}

/* scroll y units, down if y > 0 */
static int scrl(e, y, unit)
Event *e;
int y, unit;
{
	put(e, E_SCROLL, unit);
	e->x = 0;
	e->y = y;
	return 1;
}

/* an event of the kernel: 1 if e has one for Archaic */
static int take(e, v)
Event *e;
struct gfxevent *v;
{
	int b, c;

	if (v->type == EV_ABS) {
		c = (int)((long)v->value * (v->code == ABS_X ? fbw : fbh) / (GFX_ABSMAX + 1L));
		if (v->code == ABS_X)
			mx = c;
		else if (v->code == ABS_Y)
			my = c;
		moved = 1;
		return 0;
	}
	if (v->type == EV_REL)
		return v->code == REL_WHEEL && v->value ? scrl(e, -v->value, S_STEP) : 0;
	if (v->type != EV_KEY)
		return 0;
	b = v->code == BTN_LEFT ? 1 : v->code == BTN_MIDDLE ? 2 : v->code == BTN_RIGHT ? 3 : 0;
	if (b) {
		if (v->value)
			mbut |= 1 << b;
		else
			mbut &= ~(1 << b);
		moved = 0;
		curmove();
		return put(e, v->value ? E_DOWN : E_UP, b);
	}
	c = keychar(&ks, v->code, v->value);
	if (v->value == 0)
		return 0;
	switch (v->code) {
	case KEY_UP:
		return scrl(e, -1, S_STEP);
	case KEY_DOWN:
		return scrl(e, 1, S_STEP);
	case KEY_PGUP:
		return scrl(e, -1, S_PAGE);
	case KEY_PGDN:
		return scrl(e, 1, S_PAGE);
	case KEY_HOME:
		return scrl(e, 0, S_TO);
	case KEY_END:
		return scrl(e, 0x7fffffff, S_TO);
	}
	if (c == '\n' && !ks.ctrl)
		c = '\r';
	if (c == ('q' & 037))
		return put(e, E_QUIT, 0);
	return c ? put(e, E_KEY, c) : 0;
}

/* wait 0: don't wait, 1: wait for an event, 2: wait at most 1/10 s */
int g_event(e, wait)
Event *e;
int wait;
{
	long t0 = g_ms();

	for (;;) {
		while (iev < nev) {
			/* a button goes down where the pointer was: first the move */
			if (moved && mbut && ev[iev].type == EV_KEY) {
				moved = 0;
				return put(e, E_MOVE, 0);
			}
			if (take(e, &ev[iev++]))
				return 1;
		}
		nev = gfx(GFX_EVENTS, ev, NEV);
		iev = 0;
		if (nev > 0)
			continue;
		if (nev < 0)
			return put(e, E_QUIT, 0);
		if (moved) {
			moved = 0;
			curmove();
			if (mbut)
				return put(e, E_MOVE, 0);
		}
		if (wait == 0 || (wait == 2 && g_ms() - t0 >= 100L))
			return 0;
		waitio(-1, wait == 2 ? 1 : 100);
	}
}
