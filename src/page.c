/* page.c - Archaic: the page on the screen. The layout, the drawing, the
 * status line, the scroll bar, and what Archaic shows of WRP's form.
 * main.c has the rest: the loads, the mouse and the keys. page.c calls
 * nothing of main.c.
 */
#include "archaic.h"
#include "page.h"
#include "candle.h"

#define BPAD 5		/* left and right inside buttons */

int pg_winw, pg_winh, pg_vieww, pg_viewh;	/* see page.h */
int pg_fh, pg_fb, pg_cw, pg_top;
int pg_headless, pg_verbose, pg_allset;
Image pg_imgs[MAXIMG];
int pg_wrpf[MAXFORM];
static int doch;		/* page height */
static int lgx = -1, lgy;	/* Archaic's logo, right of WRP's form (-1: none) */

/* the tall picture */
Slice BIGTAB pg_slices[NSLICE] BIGTAB0;
int pg_tall = -1;
long pg_oy;
int pg_rbar;
static int tallh;		/* the frame's height */

/* Archaic's own scroll bar */
int pg_bar, pg_bpart;
#define AW 11			/* the arrow */
#define AH 11
static char *arrow[] = {
	".....#.....",
	"....#.#....",
	"...#...#...",
	"..#.....#..",
	".#.......#.",
	"####...####",
	"...#...#...",
	"...#...#...",
	"...#...#...",
	"...#...#...",
	"...#####..."
};
static long lpos = -1, lmax, lvis;	/* what g_sbar showed last */

int pg_focus = -1, pg_popup = -1, pg_pressed = -1;
int pg_px, pg_py, pg_pw, pg_ph, pg_prow;

/* the status line */
char pg_sline[200];
long pg_plen;
static long pgot;		/* its progress bar: pgot of pg_plen bytes */
static int pdone;		/* the bar's black part, as drawn */
#define SPW 13			/* the spinner: SPW x SPW, left of the status */
#ifndef REMOTE			/* (REMOTE: the display has it and turns it) */
static int spx[] = { 6, 9, 10, 9, 6, 3, 2, 3 };	/* its 8 dots, clockwise */
static int spy[] = { 2, 3, 6, 9, 10, 9, 6, 3 };
static int spinf;		/* its step, 0 to 7: the dot that leads */
#endif
int pg_spinon;
char pg_what[60];
int pg_phase;
long pg_tphase, pg_tshown;
int pg_pinfo;
int pg_kwait = -1;
static int wx;			/* the wait bar's place on the status line */
char pg_nb[24], pg_msg[200];

int pg_nbox;
char pg_nbat[80], pg_nbwhy[100];
Item pg_nbit;

int pg_ncol, pg_wrpcol, pg_cmenu;
char pg_cval[8];
int pg_direct, pg_pfoc;
char pg_kecho[61];
int pg_rsec = RDEF;
int pg_rdue;
long pg_klast;
#ifdef LIVE
#ifdef _WSLAS			/* Idris loses keys while the network is busy */
int pg_lopt = 0;
#else
int pg_lopt = 1;
#endif
int pg_loff;
int pg_lbtn = -1;
static char lvtext[] = "Lv";	/* their button's text (it has a picture) */
static long ltick = -1;		/* the second of the last pg_livetick() */
static char lstat[24];		/* the status line's live part, as drawn */
#endif
#ifdef DRAG
int pg_mcan;
#endif
char pg_empty[] = "";
static char BIGTAB stars[MAXVAL];

int pg_len(s)
char *s;
{
	int n = 0;

	while (s[n])
		++n;
	return n;
}

/* the number at the start of s */
int pg_atoin(s)
char *s;
{
	int n = 0;

	while (s && *s >= '0' && *s <= '9' && n < 10000)
		n = n * 10 + *s++ - '0';
	return n;
}

int pg_tw(s, n)
char *s;
int n;
{
	return pg_headless ? n * 6 : g_textw(s, n);
}

/* drawing on the page part of the window: clipped to it */
static void fill(x, y, w, h, c)
int x, y, w, h, c;
{
	if (y < 0) {
		h += y;
		y = 0;
	}
	if (y + h > pg_viewh)
		h = pg_viewh - y;
	if (x + w > pg_vieww)
		w = pg_vieww - x;
	if (w > 0 && h > 0)
		g_fill(x, y, w, h, c);
}

static void inv(x, y, w, h)
int x, y, w, h;
{
	if (y < 0) {
		h += y;
		y = 0;
	}
	if (y + h > pg_viewh)
		h = pg_viewh - y;
	if (x + w > pg_vieww)
		w = pg_vieww - x;
	if (w > 0 && h > 0)
		g_invert(x, y, w, h);
}

/* text: whole lines only, and only the letters left of the scroll bar */
static void text(x, y, s, n)
int x, y, n;
char *s;
{
	if (y < 0 || y + pg_fh > pg_viewh)
		return;
	while (n > 0 && x + pg_tw(s, n) > pg_vieww)
		--n;
	if (n > 0)
		g_text(x, y, s, n, 0);
}

static void box(x, y, w, h)
int x, y, w, h;
{
	fill(x, y, w, 1, 1);
	fill(x, y + h - 1, w, 1, 1);
	fill(x, y, 1, h, 1);
	fill(x + w - 1, y, 1, h, 1);
}

/* Archaic's version, at the right end of the status line */
static char *vers()
{
	static char v[24];

	if (!v[0])
		sprintf(v, "Archaic v%.12s", VERSION);
	return v;
}

#ifdef LIVE
/* The status line's live part, left of the version: the live updates are
 * on or off, and what they take of the line (livetext). Its room: as
 * wide as its longest text, or 0: WRP's form has no button for them
 * (this WRP has none), or the window is less than 4 times as wide. */
static int livew()
{
	static char *a = "Live 000 KB/s", *b = "Live 000 MB/s";
	static int w;		/* measured once: the font stays */
	int k;

	if (pg_lbtn < 0 || pg_headless)
		return 0;
	if (w <= 0) {
		w = pg_tw(a, pg_len(a));
		k = pg_tw(b, pg_len(b));
		if (k > w)
			w = k;
	}
	return w * 4 <= pg_winw ? w : 0;
}
#endif

/* its width, or 0 where the window is less than 4 times as wide (with
 * the live part: less than 3 times as wide as both. That part stays) */
static int versw()
{
	char *v = vers();
	int w = pg_tw(v, pg_len(v));

#ifdef LIVE
	if (livew() > 0 && (w + livew()) * 3 > pg_winw)
		return 0;
#endif
	return w * 4 <= pg_winw ? w : 0;
}

/* the right end of the status line's text and bars: left of the version
 * (and of the live part) */
int pg_sright()
{
	int w = versw();

#ifdef LIVE
	if (livew() > 0)
		return (w > 0 ? pg_winw - 3 * M - w : pg_winw - M) - livew() - 2 * M;
#endif
	return w > 0 ? pg_winw - 3 * M - w : pg_winw - M;
}

/* the progress bar at the right of the status line: its width */
int pg_pbarw()
{
	return pg_winw / 5 < 100 ? pg_winw / 5 : 100;
}

/* its black part, for an inside w wide */
static int pblack(w)
int w;
{
	long a = pgot, b = pg_plen;

	if (b <= 0 || a <= 0)
		return 0;
	if (a > b)
		a = b;
	while (b > 100000L) {	/* a * w must fit in a long */
		a >>= 4;
		b >>= 4;
	}
	return (int)(a * w / b);
}

/* the bar: all of it, or (all 0) only the black part that changed */
static void drawprog(all)
int all;
{
	int w = pg_pbarw(), x = pg_sright() - w, y = pg_viewh + 3, h = pg_fh - 2, b;

	if (all) {
		g_fill(x, y, w, h, 1);
		g_fill(x + 1, y + 1, w - 2, h - 2, 0);
		pdone = 0;
	}
	b = pblack(w - 4);
	if (b > pdone)
		g_fill(x + 2 + pdone, y + 2, b - pdone, h - 4, 1);
	else if (b < pdone)
		g_fill(x + 2 + b, y + 2, pdone - b, h - 4, 0);
	pdone = b;
}

/* Archaic's logo, in the top right corner: a candle (candle.h, made by
 * tools/candle.c). It is at the right end of the line of WRP's form,
 * which the address box fills up to it (stretch). While the spinner
 * turns, the candle is lit, and its flame moves a frame for each step of
 * the spinner. (REMOTE: lit, and still: each frame would go down the
 * slow line.) */
#define LGW CANW
#define LGH CANH

static void drawlogo()
{
	int y = lgy - pg_top, f = 0;

	if (lgx < 0 || y < 0 || y + LGH > pg_viewh || lgx + LGW > pg_vieww)
		return;
	if (pg_spinon)
#ifdef REMOTE
		f = 1;
#else
		f = 1 + spinf;
#endif
	g_bits(lgx, y, LGW, LGH, candle[f], (LGW + 7) / 8);
}

/* the logo again, as the spinner turns: not over an open list */
static void relogo()
{
	int y = lgy - pg_top;

	if (pg_headless || lgx < 0 || (pg_popup >= 0 && pg_px < lgx + LGW &&
		pg_px + pg_pw > lgx && pg_py < y + LGH && pg_py + pg_ph > y))
		return;
	drawlogo();
}

#ifdef REMOTE
/* the spinner at the left end of the status line: the display draws it
 * and turns it */
static void drawspin()
{
	if (!pg_headless)
		g_spin(pg_spinon, M, pg_viewh + 2 + (pg_fh - SPW) / 2);
}

void pg_spin()
{
}
#else
static void dot(b, x, y)
unsigned char *b;
int x, y;
{
	b[y * 2 + x / 8] |= 0x80 >> (x & 7);
}

/* the spinner at the left end of the status line: 8 dots in a circle,
 * the one that leads big, the 2 behind it smaller */
static void drawspin()
{
	static unsigned char b[SPW * 2];
	int j, a, x, y;

	if (pg_headless)
		return;
	for (j = 0; j < SPW * 2; ++j)
		b[j] = 0;
	for (j = 0; pg_spinon && j < 8; ++j) {
		a = (spinf - j + 8) & 7;	/* 0 leads */
		x = spx[j];
		y = spy[j];
		dot(b, x, y);
		if (a <= 2) {
			dot(b, x - 1, y);
			dot(b, x + 1, y);
			dot(b, x, y - 1);
			dot(b, x, y + 1);
		}
		if (a == 0) {
			dot(b, x - 1, y - 1);
			dot(b, x + 1, y - 1);
			dot(b, x - 1, y + 1);
			dot(b, x + 1, y + 1);
		}
	}
	g_bits(M, pg_viewh + 2 + (pg_fh - SPW) / 2, SPW, SPW, b, 2);
}

/* the spinner a step on: 8 steps a second by the display's clock, or,
 * if it has none, a step each time the network waits */
void pg_spin()
{
	long t;
	int f;

	if (!pg_spinon || pg_headless)
		return;
	t = g_ms();
	f = t < 0 ? (spinf + 1) & 7 : (int)((t / 125) & 7);
	if (f == spinf)
		return;
	spinf = f;
	drawspin();
	relogo();
	g_flush();
}
#endif

#ifdef LIVE
/* 1 if WRP tells Archaic what changes on this page (livework): a slice
 * came with its version */
int pg_livecan()
{
	int i;

	if (!pg_lopt || pg_loff || pg_tall < 0)
		return 0;
	for (i = 0; i < NSLICE; ++i)
		if (pg_slices[i].state == 2 && pg_slices[i].ver > 0)
			return 1;
	return 0;
}

/* The status line's live part: "Live off" (the button, -l 0, or none for
 * this page), "Live on" (no picture that has them is here, or no clock),
 * else what they take of the line: "Live 0.3 KB/s", "Live 12 KB/s",
 * "Live 1.2 MB/s". */
static char *livetext()
{
	static char t[24];
	long r;

	if (!pg_lopt || pg_loff)
		return "Live off";
	if (!pg_livecan() || (r = http_rate()) < 0)
		return "Live on";
	http_rtext(t, r);
	return t;
}

/* the live part of the status line */
static void drawlive()
{
	int l = livew(), w = versw(), x;

	if (l <= 0)
		return;
	x = pg_winw - M - (w > 0 ? w + 2 * M : 0) - l;
	scopy(lstat, livetext(), (int)sizeof lstat);
	g_fill(x, pg_viewh + 1, l, pg_winh - pg_viewh - 1, 0);
	g_text(x, pg_viewh + 2, lstat, pg_len(lstat), 0);
}
#endif

/* 1 if WRP's picture comes again after pg_rsec seconds with no keys (-r):
 * keys went to the page since its last picture, it is not a password
 * box, and the display has a clock (t: g_ms()). Not with live updates:
 * the typed text shows by itself. */
int pg_refreshon(t)
long t;
{
#ifdef LIVE
	if (pg_livecan())
		return 0;
#endif
	return pg_direct && pg_rdue && pg_rsec > 0 && t >= 0 && pg_pfoc != F_PASS;
}

/* The wait bar, beside the box's text while that picture is due: a block
 * for each second left (10 at most), in a box. They go out one at a time,
 * and at 0 the picture comes. */
static int waitn()
{
	return pg_rsec < 10 ? pg_rsec : 10;
}

/* the blocks left at t (0: the picture is due) */
int pg_waitleft(t)
long t;
{
	long all = pg_rsec * 1000L, left = all - (t - pg_klast);

	if (t < pg_klast || left <= 0)	/* t < pg_klast: the clock went round */
		return 0;
	return (int)((left * waitn() + all - 1) / all);
}

/* the bar: all of it, or (all 0) only the blocks */
void pg_drawwait(all)
int all;
{
	int n = waitn(), y = pg_viewh + 3, h = pg_fh - 2, j;

	if (pg_headless)
		return;
	if (all) {
		g_fill(wx, y, n * 6 + 2, h, 1);
		g_fill(wx + 1, y + 1, n * 6, h - 2, 0);
	}
	for (j = 0; j < n; ++j)	/* as far apart as the letters */
		g_fill(wx + 2 + j * 6, y + 2, 4, h - 4, j < pg_kwait);
}

void pg_drawstatus()
{
	char *v = vers();
	int n, x = M, w = pg_sright() - M, vw = versw();

	if (pg_headless)
		return;
#ifdef REMOTE
	if (!pg_spinon)		/* the display takes its own dot away */
		g_spin(0, 0, 0);
#endif
	g_fill(0, pg_viewh, pg_winw, pg_winh - pg_viewh, 0);
	g_fill(0, pg_viewh, pg_winw, 1, 1);
	if (pg_spinon) {		/* the text goes right of it */
		drawspin();
		x += SPW + M;
		w -= SPW + M;
	}
	if (pg_plen > 0) {
		drawprog(1);
		w -= pg_pbarw() + M;
	} else if (pg_rbar)	/* REMOTE: the display's own bar is there */
		w -= pg_pbarw() + M;
	if (pg_kwait >= 0)		/* the wait bar goes right of the text */
		w -= waitn() * 6 + 2 + 2 * M;
	n = pg_len(pg_sline);
	while (n > 0 && pg_tw(pg_sline, n) > w)
		--n;
	if (n > 0)
		g_text(x, pg_viewh + 2, pg_sline, n, 0);
	if (pg_kwait >= 0) {
		wx = x + (n > 0 ? pg_tw(pg_sline, n) : 0) + 2 * M;
		pg_drawwait(1);
	}
	if (vw > 0)		/* Archaic's version at the right end */
		g_text(pg_winw - M - vw, pg_viewh + 2, v, pg_len(v), 0);
#ifdef LIVE
	drawlive();		/* left of it: the live updates */
#endif
}

/* the spinner starts (on 1) or stops */
void pg_spinto(on)
int on;
{
	if (on == pg_spinon)
		return;
	pg_spinon = on;
	if (!pg_headless) {
		pg_drawstatus();
		relogo();
		g_flush();
	}
}

/* the status line to the screen, and with -v to the log */
void pg_showstatus()
{
	if (pg_headless) {
		if (pg_verbose)
			printf("status: %s\n", pg_sline);
		return;
	}
	if (pg_verbose) {
		fprintf(stderr, "archaic: %s\n", pg_sline);
		fflush(stderr);		/* SunOS 3 buffers it in a file */
	}
	pg_drawstatus();
	g_flush();
}

void say(s)
char *s;
{
	pg_plen = 0;
	pg_kwait = -1;
	pg_pinfo = 0;
	scopy(pg_sline, s, (int)sizeof pg_sline);
	pg_showstatus();
}

int pg_same(a, b)
char *a, *b;
{
	while (*a && *a == *b) {
		++a;
		++b;
	}
	return *a == *b;
}

/* status s with the progress bar at got of n bytes (n <= 0: no bar).
 * Only what changed is drawn again. */
static void sayp(s, got, n)
char *s;
long got, n;
{
	if (n < 0)
		n = 0;
	if (pg_same(s, pg_sline) && (n > 0) == (pg_plen > 0)) {
		pgot = got;
		pg_plen = n;
		if (n > 0 && !pg_headless && pblack(pg_pbarw() - 4) != pdone) {
			drawprog(0);
			g_flush();
		}
		return;
	}
	pgot = got;
	pg_plen = n;
	pg_kwait = -1;
	scopy(pg_sline, s, (int)sizeof pg_sline);
	pg_showstatus();
}

/* n bytes, for the status line */
char *pg_bytes(n)
long n;
{
	if (n < 1024)
		sprintf(pg_nb, "%ld bytes", n);
	else
		sprintf(pg_nb, "%ld KB", (n + 512) / 1024);
	return pg_nb;
}

/* The type of the picture that comes, for the status line: GIF, ABM,
 * ABM3, AB8 ... It is the answer's type (image/x-abm3) with no image/
 * and no x-, in capitals. "" if no picture comes. */
static char *ptype()
{
	static char t[12];
	char *p = http_type;
	int i;

	t[0] = 0;
	if (!strnieq(p, "image/", 6))
		return t;
	p += 6;
	if (p[0] == 'x' && p[1] == '-')
		p += 2;
	for (i = 0; p[i] && i < (int)sizeof t - 1; ++i)
		t[i] = p[i] >= 'a' && p[i] <= 'z' ? p[i] + 'A' - 'a' : p[i];
	t[i] = 0;
	return t;
}

/* what is coming, and how much of it has come */
void pg_progress()
{
	static char lab[80];
	long g = http_got, n = http_len;
	char *t = ptype();
	int k;

	if (!pg_what[0])
		return;
	/* what comes, and for a picture its type: "Picture part 3 of 9
	 * (ABM3)", "Picture part 4 of 9 (ahead, ABM3)" */
	scopy(lab, pg_what, 60);
	k = pg_len(lab);
	if (!strnieq(lab, "Picture", 7))
		;			/* a page: no type */
	else if (t[0] && k > 0 && lab[k - 1] == ')')
		sprintf(lab + k - 1, ", %s)", t);
	else if (t[0])
		sprintf(lab + k, " (%s)", t);
#ifdef REMOTE
	/* a picture goes on to the terminal, which shows its rows as they
	 * come: the line is too slow for a count of its bytes */
	if (!pg_headless && strnieq(lab, "Picture", 7)) {
		sprintf(pg_msg, "%s: %s", lab, pg_bytes(n > 0 ? n : g));
		sayp(pg_msg, 0L, 0L);
		return;
	}
#endif
	if (n > 0 && n < 1024)
		sprintf(pg_msg, "%s: %ld of %ld bytes", lab, g, n);
	else if (n > 0)
		sprintf(pg_msg, "%s: %ld of %ld KB", lab, (g + 512) / 1024,
			(n + 512) / 1024);
	else
		sprintf(pg_msg, "%s: %s", lab, pg_bytes(g));
	sayp(pg_msg, g, n);
}

/* update.c: what is coming, for the status line ("": nothing shows) */
void ui_what(s)
char *s;
{
	scopy(pg_what, s, (int)sizeof pg_what);
}

/* update.c: how much of it has come */
void ui_prog()
{
	pg_progress();
}

/* WRP's url field gets a clear button at its right end, while it has
 * text: a white x in a black circle. A click on it empties the field. */
static char *xicon[] = {
	"....###....",
	"..#######..",
	".#.#####.#.",
	".##.###.##.",
	"####.#.####",
	"#####.#####",
	"####.#.####",
	".##.###.##.",
	".#.#####.#.",
	"..#######..",
	"....###...."
};

/* picture p, w x h (24 x 24 at most), at x, y; upside down if flip */
static void pict(x, y, p, w, h, flip)
int x, y, w, h, flip;
char **p;
{
	static unsigned char b[24 * 3];
	int bpl = (w + 7) / 8, r, c;
	char *s;

	for (r = 0; r < h * bpl; ++r)
		b[r] = 0;
	for (r = 0; r < h; ++r) {
		s = p[flip ? h - 1 - r : r];
		for (c = 0; c < w && s[c]; ++c)
			if (s[c] == '#')
				b[r * bpl + c / 8] |= 0x80 >> (c & 7);
	}
	g_bits(x, y, w, h, b, bpl);
}

/* Is it WRP's url field (or the box's, with WRP's address)? They have a
 * clear button. */
int pg_isurl(it)
Item *it;
{
	if (it == &pg_nbit)
		return 1;
	return it->type == I_FIELD && it->name && strieq(it->name, "url") &&
		it->form >= 0 && it->form < MAXFORM && pg_wrpf[it->form];
}

static void drawfield(it)
Item *it;
{
	int x = it->x, y = it->y - pg_top, room = it->w - 2 * PAD - 4, n, k;
	char *s = it->val;

	fill(x + 1, y + 1, it->w - 2, it->h - 2, 0);
	box(x, y, it->w, it->h);
	n = pg_len(s);
	if (pg_isurl(it)) {
		room -= XW + PAD;
		k = y + (it->h - XW) / 2;
		if (n > 0 && k >= 0 && k + XW <= pg_viewh &&
			x + it->w - 1 - PAD <= pg_vieww)
			pict(x + it->w - 1 - PAD - XW, k, xicon, XW, XW, 0);
	}
	if (it->pass) {
		for (k = 0; k < n; ++k)
			stars[k] = '*';
		s = stars;
	}
	for (k = n; k > 0 && pg_tw(s + n - k, k) > room; --k)
		;
#ifdef REMOTE
	/* a slow line: a text that is too long moves 8 letters at a time,
	 * so that most keys change one letter on the screen, not all */
	if (k < n)
		k = n - (n - k + 7) / 8 * 8;
	if (k < 0)
		k = 0;
#endif
	text(x + 1 + PAD, y + 1 + PAD, s + n - k, k);
	if (it == &pg_nbit || (pg_focus >= 0 && it == &items[pg_focus]))
		fill(x + 1 + PAD + pg_tw(s + n - k, k), y + 1 + PAD, 1, pg_fh, 1);
}

/* WRP's buttons get pictures, like the buttons of a real browser. (WRP
 * names them with 2 letters because old browsers can only show text on
 * a button.) Bk back, St stop, Re reload, Up and Dn scroll the page;
 * Bs and Rt are Backspace and Return for the K field. # is black. */
#define IW 13
#define IH 11
static char *icons[] = {
	"Bk",
	".....#.......",
	"....##.......",
	"...###.......",
	"..####.......",
	".############",
	"#############",
	".############",
	"..####.......",
	"...###.......",
	"....##.......",
	".....#.......",
	"St",
	"....#####....",
	"...#.....#...",
	"..#.#####.#..",
	".#.#######.#.",
	".#.#######.#.",
	".#.#######.#.",
	".#.#######.#.",
	".#.#######.#.",
	"..#.#####.#..",
	"...#.....#...",
	"....#####....",
	"Re",
	"....#####..#.",
	"..#######.##.",
	"..###...####.",
	".##.....####.",
	".##....#####.",
	".##..........",
	".##..........",
	".##.......##.",
	"..###...###..",
	"..#########..",
	"....#####....",
	"Up",
	"......#......",
	".....###.....",
	"....#####....",
	"...#######...",
	"..#########..",
	".###########.",
	".....###.....",
	".....###.....",
	".....###.....",
	".....###.....",
	".....###.....",
	"Dn",
	".....###.....",
	".....###.....",
	".....###.....",
	".....###.....",
	".....###.....",
	".###########.",
	"..#########..",
	"...#######...",
	"....#####....",
	".....###.....",
	"......#......",
	"Bs",
	".....########",
	"....#########",
	"...##########",
	"..####.###.##",
	".######.#.###",
	"########.####",
	".######.#.###",
	"..####.###.##",
	"...##########",
	"....#########",
	".....########",
	"Rt",
	"...........##",
	"...........##",
	"...#.......##",
	"..##.......##",
	".###.......##",
	"#############",
	"#############",
	".###.........",
	"..##.........",
	"...#.........",
	".............",
	0
};

#ifdef LIVE
/* The button for the live updates (WRP's lv, see pg_wrpforms): a sender and
 * its waves. The button is black while they are on. */
static char *lvicon[] = {
	".............",
	"..#.......#..",
	".#..#...#..#.",
	"#..#.....#..#",
	"#..#.###.#..#",
	"#..#.###.#..#",
	"#..#.###.#..#",
	"#..#.....#..#",
	".#..#...#..#.",
	"..#.......#..",
	"............."
};
#endif

/* the picture of button it, or 0: only WRP's buttons (NAME=Fn) have one,
 * and the button for the live updates */
char **pg_icon(it)
Item *it;
{
	int i;

#ifdef LIVE
	if (pg_lbtn >= 0 && it == &items[pg_lbtn] && it->type == I_BUTTON)
		return lvicon;
#endif
	if (it->type != I_BUTTON || it->form < 0 || it->form >= MAXFORM ||
		!pg_wrpf[it->form] || !it->name || !strieq(it->name, "Fn") ||
		!it->text)
		return (char **)0;
	for (i = 0; icons[i]; i += IH + 1)
		if (strieq(icons[i], it->text))
			return &icons[i + 1];
	return (char **)0;
}

/* a picture p at x, y: only when all of it is on the page part. It is IH
 * rows high, and as wide as its rows. */
static void drawicon(x, y, p)
int x, y;
char **p;
{
	int w;

	w = pg_len(p[0]);
	if (y >= 0 && y + IH <= pg_viewh && x + w <= pg_vieww)
		pict(x, y, p, w, IH, 0);
}

/* WRP's one-letter labels get pictures too: Z a magnifying glass for the
 * zoom, C a palette for the colors, D a dither pattern, K a keyboard for
 * the keys to send. On a black and white display, C (WRP's one menu) has
 * only the dither: it gets D's picture. Z and D are narrower than the
 * others: with the 3B1's 9-pixel font, WRP's form then still fits on one
 * line (680 of 682). */
static char *kicon[] = {
	".............",
	".###########.",
	"#############",
	"##.#.#.#.#.##",
	"#############",
	"###.#.#.#.###",
	"#############",
	"##.#.....#.##",
	"#############",
	".###########.",
	"............."
};

static char *cicon[] = {
	"...#######...",
	".###########.",
	"##..##..#####",
	"##..##..#####",
	"#############",
	"#..##########",
	"#..######....",
	"########.....",
	"########.....",
	".#########...",
	"...#######..."
};

static char *zicon[] = {
	"..####.....",
	".##..##....",
	"##....##...",
	"#......#...",
	"#......#...",
	"##....##...",
	".##..###...",
	"..#######..",
	".......###.",
	"........###",
	".........##"
};

static char *dicon[] = {
	".........",
	"#.#.#.#.#",
	".#.#.#.#.",
	"#.#.#.#.#",
	".#.#.#.#.",
	"#.#.#.#.#",
	".#.#.#.#.",
	"#.#.#.#.#",
	".#.#.#.#.",
	"#.#.#.#.#",
	"........."
};

/* the picture of word it, or 0: only the label of WRP's K field and of
 * its C, Z and D menus has one. A label is the word just before them,
 * their NAME. */
char **pg_lpict(it)
Item *it;
{
	Item *f = it + 1;

	if (it->type != I_TEXT || it->href || it->form < 0 ||
		it->form >= MAXFORM || !pg_wrpf[it->form] ||
		it - items + 1 >= nitems || f->form != it->form || !f->name ||
		!strieq(it->text, f->name))
		return (char **)0;
	if (f->type == I_FIELD && strieq(f->name, "k"))
		return kicon;
	if (f->type != I_SELECT)
		return (char **)0;
	if (strieq(f->name, "c"))	/* black and white: WRP's one menu */
		return pg_cmenu ? cicon : dicon;
	if (strieq(f->name, "z"))
		return zicon;
	if (strieq(f->name, "d"))
		return dicon;
	return (char **)0;
}

static void drawbutton(i)
int i;
{
	Item *it = &items[i];
	int x = it->x, y = it->y - pg_top, w = it->w, h = it->h, n;
	char **p = pg_icon(it);

	fill(x, y, w, h, 0);
	box(x, y, w - 1, h - 1);
	fill(x + 1, y + h - 1, w - 1, 1, 1);	/* shadow */
	fill(x + w - 1, y + 1, 1, h - 1, 1);
	if (p)
		drawicon(x + (w - 1 - IW) / 2, y + 1 + (h - 3 - IH) / 2, p);
	else {
		n = pg_len(it->text);
		text(x + (w - 1 - pg_tw(it->text, n)) / 2, y + 1 + PAD, it->text,
			n);
	}
	if (i == pg_pressed)
		inv(x + 1, y + 1, w - 3, h - 3);
#ifdef LIVE
	else if (i == pg_lbtn && pg_lopt && !pg_loff)	/* they are on: black */
		inv(x + 1, y + 1, w - 3, h - 3);
#endif
}

static void drawselect(i)
int i;
{
	Item *it = &items[i];
	int x = it->x, y = it->y - pg_top, w = it->w, h = it->h, a = h - 2, n, j;
	char *s = it->sel >= 0 ? opts[it->opt + it->sel].text : pg_empty;

	fill(x + 1, y + 1, w - 2, h - 2, 0);
	box(x, y, w, h);
	n = pg_len(s);
	while (n > 0 && pg_tw(s, n) > w - a - 2 * PAD - 3)
		--n;
	text(x + 1 + PAD, y + 1 + PAD, s, n);
	fill(x + w - 1 - a, y + 1, 1, h - 2, 1);	/* the arrow */
	for (j = 0; j < 4; ++j)
		fill(x + w - 1 - a / 2 - 3 + j, y + h / 2 - 2 + j, 7 - 2 * j, 1, 1);
}

/* rows r up to r + h of picture im, at x, y */
static void drawpic(x, y, w, h, im, r)
int x, y, w, h;
Image *im;
long r;
{
	unsigned char *p = im->bits + r * im->bpl;

	if (im->depth != 8)
		g_bits(x, y, w, h, p, im->bpl);
	else if (im->pal)
		g_pix(x, y, w, h, p, im->bpl, im->pal);
}

/* screen rows r0 up to r1 of the tall picture's frame: the slices that
 * are here, white where none is (rows still on their way). Each pixel
 * is drawn once, so a scroll shows no white first (redraw, blank). */
void pg_drawtall(r0, r1)
int r0, r1;
{
	Item *it = &items[pg_tall];
	Slice *s = pg_slices;
	int y = it->y - pg_top, a, b, i, sb, w, fw;
	long p = 0, q;

	a = y > r0 ? y : r0;
	if (a < 0)
		a = 0;
	b = y + it->h;
	if (b > r1)
		b = r1;
	if (b > pg_viewh)
		b = pg_viewh;
	fw = it->x + it->w > pg_vieww ? pg_vieww - it->x : it->w;
	if (fw <= 0)
		return;
#ifdef REMOTE
	if (!pg_headless) {	/* the display has the slices: it draws them */
		if (a < b)
			g_view(it->x, y, fw, it->h, pg_oy, a, b);
		return;
	}
#endif
	while (a < b) {
		/* the slice at row a; or else, where the next one starts */
		q = b;
		for (i = 0; i < NSLICE; ++i) {
			s = &pg_slices[i];
			if (!s->state || !s->im.bits)
				continue;
			p = y + s->y0 - pg_oy;	/* the screen row of its first row */
			if (p <= a && p + s->im.h > a)
				break;
			if (p > a && p < q)
				q = p;
		}
		if (i == NSLICE) {
			fill(it->x, a, fw, (int)q - a, 0);
			a = (int)q;
			continue;
		}
		sb = p + s->im.h < b ? (int)(p + s->im.h) : b;
		w = it->x + s->im.w > pg_vieww ? pg_vieww - it->x : s->im.w;
		if (w > 0)
			drawpic(it->x, a, w, sb - a, &s->im, a - p);
		if (w < fw)
			fill(it->x + w, a, fw - w, sb - a, 0);
		a = sb;
	}
}

/* screen rows r0 up to r1 of image item i */
void pg_drawimage(i, r0, r1)
int i, r0, r1;
{
	Item *it = &items[i];
	Image *im = it->img >= 0 ? &pg_imgs[it->img] : 0;
	int y = it->y - pg_top, a, b, w;

	if (i == pg_tall) {
		pg_drawtall(r0, r1);
		return;
	}
	if (!im || !im->bits) {
		box(it->x, y, it->w, it->h);
		return;
	}
	a = y > r0 ? y : r0;
	if (a < 0)
		a = 0;
	b = y + im->h;
	if (b > r1)
		b = r1;
	if (b > pg_viewh)
		b = pg_viewh;
	w = it->x + im->w > pg_vieww ? pg_vieww - it->x : im->w;
	if (b > a && w > 0)
		drawpic(it->x, a, w, b - a, im, (long)(a - y));
}

void pg_drawpop()
{
	Item *it = &items[pg_popup];
	Opt *o;
	int j, n, ty;

#ifdef REMOTE
	g_hole(pg_px, pg_py, pg_pw, pg_ph);	/* no rows of a slice that comes show here */
#endif
	fill(pg_px, pg_py, pg_pw, pg_ph, 0);
	box(pg_px, pg_py, pg_pw, pg_ph);
	for (j = 0; j < it->nopt && 1 + (j + 1) * pg_prow < pg_ph; ++j) {
		o = &opts[it->opt + j];
		ty = pg_py + 1 + j * pg_prow;
		n = pg_len(o->text);
		while (n > 0 && pg_tw(o->text, n) > pg_pw - 2 * PAD - 2)
			--n;
		text(pg_px + 1 + PAD, ty + 1, o->text, n);
		if (o->dis)		/* can't be chosen: a dotted line */
			for (n = 0; n < pg_pw - 2 * PAD - 2; n += 2)
				fill(pg_px + 1 + PAD + n, ty + pg_prow / 2, 1, 1, 1);
		if (j == it->sel)
			inv(pg_px + 1, ty, pg_pw - 2, pg_prow);
	}
}

/* how far the page scrolls: to its end. With a tall picture, only to the
 * end of the frame, if the window is too small for all of it: the form
 * stays at the top, and WRP's last line below the window. */
int pg_maxtop()
{
	int m;

	if (pg_tall >= 0)
		m = items[pg_tall].y + items[pg_tall].h + M - pg_viewh;
	else
		m = doch - pg_viewh;
	return m > 0 ? m : 0;
}

/* The page's place, for the scroll bar: top and the frame's pg_oy as one
 * number, 0 up to pg_maxpos(). Down, the picture moves first in its frame,
 * then the page (if the frame does not fit); up, first the page. */
long pg_curpos()
{
	return pg_top + (pg_tall >= 0 ? pg_oy : 0L);
}

long pg_maxpos()
{
	return pg_maxtop() + (pg_tall >= 0 ? items[pg_tall].ih - items[pg_tall].h : 0L);
}

/* how much of it shows: the frame, or the page part */
static long vispos()
{
	return pg_tall >= 0 ? (long)items[pg_tall].h : (long)pg_viewh;
}

/* Archaic's scroll bar: the shaft is rows *a up to *b (with the lines
 * of the arrow boxes), the elevator rows *ey up to *ey + *eh. 0 if the
 * page part is too low for an elevator. */
int pg_barpos(a, b, ey, eh)
int *a, *b, *ey, *eh;
{
	long m = pg_maxpos(), v = vispos(), t;

	*a = SBH;
	*b = pg_viewh - SBH;
	t = *b - *a;
	*ey = *a;
	*eh = (int)t;
	if (t < SBH + 2)
		return 0;
	if (m > 0) {
		*eh = (int)(t * v / (v + m));
		if (*eh < SBH)
			*eh = SBH;
		*ey = *a + (int)((t - *eh) * pg_curpos() / m);
	}
	return 1;
}

/* the dots of the shaft: 1 in 8, as GEM's */
static unsigned char pat[68 * 2];

/* the shaft at x, w wide, rows y0 up to y1 */
static void shaft(x, w, y0, y1)
int x, w, y0, y1;
{
	int y, n;

	for (y = y0; y < y1; y += n) {
		n = y1 - y < 64 ? y1 - y : 64;
		g_bits(x, y, w, n, pat + 2 * (y & 3), 2);
	}
}

/* an arrow box of the bar at x, y (w is 16): the arrow up, or down if
 * flip; black while it is held down. One g_bits, so it does not
 * flicker when it repeats. */
static void arrowbox(x, y, w, flip, held)
int x, y, w, flip, held;
{
	static unsigned char b[SBH * 2];
	int r, c, k, ax = (w - AW) / 2, ay = flip ? (SBH - AH + 1) / 2 :
		(SBH - AH) / 2;
	char *s;

	for (r = 0; r < SBH; ++r) {
		b[2 * r] = b[2 * r + 1] = held ? 0377 : 0;
		if (r < ay || r >= ay + AH)
			continue;
		s = arrow[flip ? AH - 1 - (r - ay) : r - ay];
		for (c = 0; c < AW && s[c]; ++c)
			if (s[c] == '#') {
				k = ax + c;
				b[2 * r + k / 8] ^= 0200 >> (k & 7);
			}
	}
	g_bits(x, y, w, SBH, b, 2);
}

/* Archaic's scroll bar. Each pixel is drawn once: no white first. */
void pg_drawbar()
{
	static int made;
	int x = pg_vieww + 1, w = SBW - 1, a, b, ey, eh, y;

	if (!made) {
		for (y = 0; y < 68; ++y)
			pat[2 * y] = pat[2 * y + 1] = (y & 1) ? ((y & 2) ? 0x11 : 0x44) : 0;
		made = 1;
	}
	g_fill(pg_vieww, 0, 1, pg_viewh, 1);		/* the line left of it */
	if (pg_viewh < 2 * SBH + 2) {
		g_fill(x, 0, w, pg_viewh, 0);
		return;
	}
	arrowbox(x, 0, w, 0, pg_bpart == B_UP);
	g_fill(x, SBH, w, 1, 1);
	arrowbox(x, pg_viewh - SBH, w, 1, pg_bpart == B_DN);
	g_fill(x, pg_viewh - SBH - 1, w, 1, 1);
	if (!pg_barpos(&a, &b, &ey, &eh)) {
		g_fill(x, SBH + 1, w, pg_viewh - 2 * SBH - 2, 0);
		return;
	}
	shaft(x, w, a + 1, ey);			/* above the elevator, */
	shaft(x, w, ey + eh, b - 1);		/* and below it */
	g_fill(x, ey + 1, w, eh - 2, 0);	/* the elevator */
	g_fill(x, ey, w, 1, 1);
	g_fill(x, ey + eh - 1, w, 1, 1);
}

/* the scroll bar shows the page's place: Archaic's own, or the system's */
void pg_showbar()
{
	long p, m, v;

	if (pg_headless)
		return;
	if (pg_bar) {
		pg_drawbar();
		return;
	}
	p = pg_curpos();
	m = pg_maxpos();
	v = vispos();
	if (p != lpos || m != lmax || v != lvis) {
		lpos = p;
		lmax = m;
		lvis = v;
		g_sbar(p, m, v);
	}
}

/* white for x0 up to x1, y0 up to y1 of the page part, but not under the
 * tall picture's frame: pg_drawtall() draws all of that */
static void blank(x0, y0, x1, y1)
int x0, y0, x1, y1;
{
	Item *it;
	int fx0, fx1, fy0, fy1, a, b;

	if (pg_tall < 0) {
		fill(x0, y0, x1 - x0, y1 - y0, 0);
		return;
	}
	it = &items[pg_tall];
	fx0 = it->x;
	fx1 = it->x + it->w;
	fy0 = it->y - pg_top;
	fy1 = fy0 + it->h;
	if (fx0 >= x1 || fx1 <= x0 || fy0 >= y1 || fy1 <= y0) {
		fill(x0, y0, x1 - x0, y1 - y0, 0);
		return;
	}
	if (y0 < fy0)		/* above the frame, */
		fill(x0, y0, x1 - x0, fy0 - y0, 0);
	if (y1 > fy1)		/* below it, */
		fill(x0, fy1, x1 - x0, y1 - fy1, 0);
	a = y0 > fy0 ? y0 : fy0;
	b = y1 < fy1 ? y1 : fy1;
	if (x0 < fx0)		/* left of it, */
		fill(x0, a, fx0 - x0, b - a, 0);
	if (x1 > fx1)		/* right of it */
		fill(fx1, a, x1 - fx1, b - a, 0);
}

/* the box in the middle of an empty window (pg_nbox): its title in white
 * on black, the field with WRP's address, then its lines */
static void drawnbox()
{
	static char b[120];
	static char *ln[6];
	int n, i, k, w, h, x, y, lh = pg_fh + 2, tb = pg_fh + 6, fx = 2 * PAD + 2;

	if (pg_headless || nitems > 0 || !pg_nbox)
		return;
	ln[1] = "Address: ";
	n = 2;
	if (pg_nbox == NB_FAIL || pg_nbox == NB_STOP) {
		ln[0] = "Not connected to WRP";
		if (pg_nbox == NB_FAIL) {
			ln[0] = "Unable to connect to WRP";
			sprintf(b, "Error: %.100s", pg_nbwhy);
			ln[n++] = b;
		}
		ln[n++] = "";
		ln[n++] = "Ensure WRP is up and running, or type its address.";
		ln[n++] = "Return: connect";
	} else {
		ln[0] = pg_nbox == NB_CONNECT ? "Connecting to WRP" :
			"Waiting for WRP";
		ln[n++] = "Esc: stop";
	}
	w = 50 * pg_cw;			/* as wide with each title */
	for (i = 0; i < n; ++i)
		if ((k = pg_tw(ln[i], pg_len(ln[i]))) > w)
			w = k;
	w += 4 * pg_cw + 4;		/* 2 letters each side, the border */
	if (w > pg_vieww)
		w = pg_vieww;
	h = tb + (n - 1) * lh + fx + 2 * (lh / 2) + 2;	/* fx: the field is higher */
	x = (pg_vieww - w) / 2;
	/* as high with each title, so that the field stays where it is */
	y = (pg_viewh - h - (6 - n) * lh) / 2;
	if (x < 0)
		x = 0;
	if (y < 0)
		y = 0;
	fill(x, y, w, tb, 1);			/* the title bar, */
	fill(x, y + tb, 2, h - tb, 1);		/* the border, */
	fill(x + w - 2, y + tb, 2, h - tb, 1);
	fill(x + 2, y + h - 2, w - 4, 2, 1);
	fill(x + 2, y + tb, w - 4, h - tb - 2, 0);	/* the inside */
	k = pg_len(ln[0]);
	i = x + (w - pg_tw(ln[0], k)) / 2;
	while (k > 0 && i + pg_tw(ln[0], k) > pg_vieww)
		--k;
	if (k > 0 && y + 3 + pg_fh <= pg_viewh)
		g_text(i, y + 3, ln[0], k, 1);
	x += 2 + 2 * pg_cw;		/* the lines, */
	y += tb + lh / 2 + 1;
	text(x, y + PAD, ln[1], pg_len(ln[1]));
	for (i = 2; i < n; ++i)
		text(x, y + fx + (i - 1) * lh, ln[i], pg_len(ln[i]));
	k = pg_tw(ln[1], pg_len(ln[1]));	/* and the field, up to their end */
	pg_nbit.x = x + k;
	pg_nbit.y = y - 1 + pg_top;
	pg_nbit.w = w - 4 * pg_cw - 4 - k;
	pg_nbit.h = pg_fh + 2 * PAD + 2;
	drawfield(&pg_nbit);
}

/* the box's field again: its text changed */
void pg_boxfield()
{
	if (pg_headless || nitems > 0 || !pg_nbox)
		return;
	drawfield(&pg_nbit);
	g_flush();
}

/* draw the part x, y, w, h of the window again */
void pg_redraw(rx, ry, rw, rh)
int rx, ry, rw, rh;
{
	Item *it;
	int i, y, r1 = ry + rh, r = rx + rw;
	char **p;

	if (pg_headless)
		return;
#ifdef REMOTE
	if (pg_popup < 0)		/* the list is gone: see pg_drawpop */
		g_hole(0, 0, 0, 0);
#endif
	if (r > pg_vieww)
		r = pg_vieww;
	if (ry < pg_viewh && rx < r) {
		blank(rx, ry, r, r1);
		for (i = 0; i < nitems; ++i) {
			it = &items[i];
			y = it->y - pg_top;
			if (it->w <= 0 || it->h <= 0 || y >= r1 || y + it->h <= ry ||
				it->x >= r || it->x + it->w <= rx)
				continue;
			switch (it->type) {
			case I_TEXT:
				if ((p = pg_lpict(it)) != 0) {
					drawicon(it->x, y, p);
					break;
				}
				text(it->x, y, it->text, pg_len(it->text));
				if (it->href)
					fill(it->x, y + pg_fb + 1, it->w, 1, 1);
				break;
			case I_FIELD:
				drawfield(it);
				break;
			case I_BUTTON:
				drawbutton(i);
				break;
			case I_SELECT:
				drawselect(i);
				break;
			case I_IMAGE:
				pg_drawimage(i, ry, r1);
				break;
			}
		}
		if (lgx >= 0 && lgx < r && lgx + LGW > rx && lgy - pg_top < r1 &&
			lgy - pg_top + LGH > ry)
			drawlogo();
		drawnbox();
		if (pg_popup >= 0 && ry < pg_py + pg_ph && r1 > pg_py && rx < pg_px + pg_pw &&
			r > pg_px)
			pg_drawpop();
	}
	if (ry < pg_viewh && (!pg_bar || rx + rw > pg_vieww))
		pg_showbar();
	if (r1 > pg_viewh)
		pg_drawstatus();
	g_flush();
}

void pg_drawone(i)
int i;
{
	if (i >= 0 && i < nitems)
		pg_redraw(items[i].x, items[i].y - pg_top, items[i].w, items[i].h);
}

#ifdef LIVE
/* The status line's live part again, if its text is another one now:
 * what the updates take is of the last seconds, so it changes with no
 * update too. Once a second at most: ui_poll() calls it all the time. */
void pg_livetick()
{
	long t;

	if (pg_headless || livew() <= 0 || (t = g_ms()) < 0 || t / 1000 == ltick)
		return;
	ltick = t / 1000;
	if (pg_same(livetext(), lstat))
		return;
	drawlive();
	g_flush();
}

/* 1 while the status line says that the live updates took bytes a moment
 * ago: the number is to go down to 0, with no update */
int pg_livebusy()
{
	return lstat[5] >= '0' && lstat[5] <= '9' &&
		!pg_same(lstat, "Live 0.0 KB/s");
}

/* the live updates are on or off now: their button and the status line's
 * live part again */
void pg_liveshow()
{
	if (pg_headless)
		return;
	pg_drawone(pg_lbtn);
	drawlive();
	g_flush();
}

#endif

/* http.c: what http_open() does now (H_CONNECT, H_WAIT, H_BODY; 0 at
 * the end). ui_poll() counts the seconds of the wait. With no page,
 * the box in the middle says it too. */
void ui_note(p)
int p;
{
	int k;

	pg_phase = p;
	pg_tphase = now();
	pg_tshown = 0;
	if (p == H_CONNECT)
		sprintf(pg_nbat, "%.60s:%d", http_host, http_port);
	if (nitems == 0 && (p == H_CONNECT || p == H_WAIT)) {
		k = p == H_CONNECT ? NB_CONNECT : NB_WAIT;
		if (pg_nbox != k) {
			pg_nbox = k;
			pg_redraw(0, 0, pg_winw, pg_viewh);
		}
	}
	if (!p || !pg_what[0])
		return;
	if (p == H_CONNECT)
		sprintf(pg_msg, "%.50s: connecting to %.60s port %d", pg_what,
			http_host, http_port);
	else if (p == H_WAIT)
		sprintf(pg_msg, "%.50s: waiting for %.60s", pg_what, http_host);
	else {
		pg_progress();
		return;
	}
	say(pg_msg);
}

void pg_openpop(i)
int i;
{
	Item *it = &items[i];
	int j, k, w;

	pg_prow = pg_fh + 2;
	w = it->w;
	for (j = 0; j < it->nopt; ++j) {
		k = pg_tw(opts[it->opt + j].text, pg_len(opts[it->opt + j].text)) + 2 * PAD + 2;
		if (k > w)
			w = k;
	}
	if (w > pg_vieww)
		w = pg_vieww;
	k = it->nopt;
	if (k * pg_prow + 2 > pg_viewh)
		k = (pg_viewh - 2) / pg_prow;
	pg_pw = w;
	pg_ph = k * pg_prow + 2;
	pg_px = it->x;
	if (pg_px + pg_pw > pg_vieww)
		pg_px = pg_vieww - pg_pw;
	if (pg_px < 0)
		pg_px = 0;
	pg_py = it->y - pg_top + it->h;
	if (pg_py + pg_ph > pg_viewh)
		pg_py = it->y - pg_top - pg_ph;
	if (pg_py < 0)
		pg_py = pg_viewh - pg_ph;
	if (pg_py < 0)
		pg_py = 0;
	pg_popup = i;
	if (!pg_headless) {
		pg_drawpop();
		g_flush();
	}
}

void pg_closepop()
{
	if (pg_popup < 0)
		return;
	pg_popup = -1;
	pg_redraw(pg_px, pg_py, pg_pw, pg_ph);
}

static void size(it)
Item *it;
{
	Image *im;
	int j, k, w;
	char **p;

	it->w = it->h = 0;
	switch (it->type) {
	case I_TEXT:
		if ((p = pg_lpict(it)) != 0) {
			it->w = pg_len(p[0]);
			it->h = IH;
			break;
		}
		it->w = pg_tw(it->text, pg_len(it->text));
		it->h = pg_fh;
		break;
	case I_FIELD:
		it->w = it->size * pg_cw + 2 * PAD + 4;
		if (pg_isurl(it))		/* and its clear button */
			it->w += XW + PAD;
#ifdef LIVE
		/* the button for the live updates takes its room from the
		 * address box: WRP's form is as long as with no such
		 * button, and stays on one line where it was (the 3B1:
		 * 680 of 682) */
		if (pg_isurl(it) && pg_lbtn >= 0 && it->size > 8)
			it->w -= IW + 2 * BPAD + 3 + pg_cw;
#endif
		it->h = pg_fh + 2 * PAD + 2;
		break;
	case I_BUTTON:
		it->w = (pg_icon(it) ? IW : pg_tw(it->text, pg_len(it->text))) +
			2 * BPAD + 3;
		it->h = pg_fh + 2 * PAD + 2;
		break;
	case I_SELECT:
		w = 2 * pg_cw;
		for (j = 0; j < it->nopt; ++j) {
			k = pg_tw(opts[it->opt + j].text, pg_len(opts[it->opt + j].text));
			if (k > w)
				w = k;
		}
		it->h = pg_fh + 2 * PAD + 2;
		it->w = w + 2 * PAD + 3 + it->h - 2;
		break;
	case I_IMAGE:
		im = it->img >= 0 ? &pg_imgs[it->img] : 0;
		if (pg_tall >= 0 && it == &items[pg_tall]) {	/* the tall picture's frame */
			it->w = it->iw;
			it->h = tallh;
		} else if (im && im->w > 0) {
			it->w = im->w;
			it->h = im->h;
		} else {
			it->w = it->iw > 0 ? it->iw : 24;
			it->h = it->ih > 0 ? (int)it->ih : 24;
		}
		break;
	}
}

/* The line of items l0 up to i, at y, ends at x. If WRP's url field is
 * in it, the field gets the room left in the line: the items right of it
 * go to the right end. Right of them goes Archaic's logo, if it fits.
 * Returns the line's height (the logo's, if that is more). */
static int stretch(l0, i, x, y, lh)
int l0, i, x, y, lh;
{
	int j, u, d = pg_vieww - M - x;

	for (u = l0; u < i && !(pg_isurl(&items[u]) && items[u].w > 0); ++u)
		;
	if (u >= i || d < 0)
		return lh;
	if (d >= LGW + 2 * M) {		/* the logo fits */
		if (LGH > lh)
			lh = LGH;
		lgx = pg_vieww - M - LGW;
		lgy = y + (lh - LGH) / 2;
		d -= LGW + 2 * M;
	}
	items[u].w += d;
	for (j = u + 1; j < i; ++j)
		items[j].x += d;
	return lh;
}

/* place the items in lines, left to right, as wide as the window */
static void place()
{
	Item *it;
	int i, j, x, y, lh, l0, sp, gap;

	lgx = -1;
	x = y = M;
	lh = l0 = 0;
	gap = 1;		/* no gap needed: nothing since the last one */
	for (i = 0; i <= nitems; ++i) {
		it = i < nitems ? &items[i] : 0;
		if (it)
			size(it);
		if (!it || it->type == I_BR || it->type == I_PARA) {
			if (lh > 0) {
				lh = stretch(l0, i, x, y, lh);
				for (j = l0; j < i; ++j)
					items[j].y = y + (lh - items[j].h) / 2;
				y += lh + 2;
				gap = 0;
			} else if (it && it->type == I_BR && y > M)
				y += pg_fh / 2;
			if (it && it->type == I_PARA && !gap && y > M) {
				y += pg_fh / 2;
				gap = 1;
			}
			if (it)
				it->x = x, it->y = y;
			x = M;
			lh = 0;
			l0 = i + 1;
			continue;
		}
		if (it->w <= 0) {
			it->x = x;
			continue;
		}
		sp = it->sp && x > M ? pg_cw : 0;
		if (x + sp + it->w > pg_vieww - M && x > M) {
			lh = stretch(l0, i, x, y, lh);
			for (j = l0; j < i; ++j)
				items[j].y = y + (lh - items[j].h) / 2;
			y += lh + 2;
			gap = 0;
			x = M;
			sp = lh = 0;
			l0 = i;
		}
		it->x = x + sp;
		x = it->x + it->w;
		if (it->h > lh)
			lh = it->h;
	}
	doch = y + M;
}

/* place the items; the tall picture's frame goes down to the bottom of
 * the window, but not past the end of the picture */
void pg_layout()
{
	Item *it;
	int h;

	tallh = pg_viewh;
	place();
	if (pg_tall < 0)
		return;
	it = &items[pg_tall];
	h = pg_viewh - it->y - M;
	if (h < 50)
		h = 50;
	if (h > it->ih)
		h = (int)it->ih;
	tallh = h;
	place();
}

/* Is it WRP's one menu for the colors and the dither? Its lines are a
 * number and a letter, as 256d, 128n and 2p. An older WRP's C has only
 * numbers, and its D menu has the dither of 2 colors. */
static int onemenu(it)
Item *it;
{
	char *v;
	int j, n;

	if (it->type != I_SELECT || !it->name || !strieq(it->name, "c"))
		return 0;
	for (j = 0; j < it->nopt; ++j) {
		v = opts[it->opt + j].val;
		n = v ? pg_len(v) : 0;
		if (n > 1 && v[0] >= '0' && v[0] <= '9' &&
			v[n - 1] >= 'a' && v[n - 1] <= 'z')
			return 1;
	}
	return 0;
}

/* Is it one of WRP's settings that Archaic sets itself? w and h always;
 * m, t and c unless -a, and c not if its menu is shown: on a display with
 * colors, and WRP's one menu on a black and white one (not with -c n:
 * then Archaic asks for n colors). */
int pg_ours(it)
Item *it;
{
	static char *set[] = { "w", "h", "m", "t", "c" };
	int i;

	if (it->form < 0 || it->form >= MAXFORM || !pg_wrpf[it->form] || !it->name)
		return 0;
	for (i = 0; i < (pg_allset ? 2 : 5); ++i)
		if (strieq(it->name, set[i]))
			return i < 4 || !(pg_cmenu || (pg_ncol == 2 && onemenu(it)));
	return 0;
}

/* Is it WRP's C menu, shown? */
int pg_iscmenu(it)
Item *it;
{
	return it->type == I_SELECT && it->name && strieq(it->name, "c") &&
		it->form >= 0 && it->form < MAXFORM && pg_wrpf[it->form];
}

/* Is it WRP's D menu: what WRP dithers in a black and white picture?
 * (An older WRP: a newer one has it in C.) */
int pg_isdmenu(it)
Item *it;
{
	return it->type == I_SELECT && it->name && strieq(it->name, "d") &&
		it->form >= 0 && it->form < MAXFORM && pg_wrpf[it->form];
}

/* WRP's C menu: the line chosen last (pg_cval), else (pg_wrpcol) WRP's line,
 * else the first line of the number nearest pg_ncol, and not above it if it
 * can. In WRP's one menu, the first line of a number is WRP's default for
 * it, as 256d and 216n. */
static void setcol(it)
Item *it;
{
	Opt *o;
	int j, v, best = -1, bv = 0;

	for (j = 0; pg_cval[0] && j < it->nopt; ++j) {
		o = &opts[it->opt + j];
		if (!o->dis && o->val && strieq(o->val, pg_cval)) {
			it->sel = j;
			return;
		}
	}
	if (pg_wrpcol && it->sel >= 0 && it->sel < it->nopt) {
		/* WRP's SELECTED line: its -g, 216n by default */
		v = pg_atoin(opts[it->opt + it->sel].val);
		if (v >= 2 && v <= 256)
			pg_ncol = v;
		return;
	}
	for (j = 0; j < it->nopt; ++j) {
		o = &opts[it->opt + j];
		v = pg_atoin(o->val);
		if (o->dis || v < 2)
			continue;
		if (best < 0 || (v <= pg_ncol ? bv > pg_ncol || v > bv :
			bv > pg_ncol && v < bv)) {
			best = j;
			bv = v;
		}
	}
	if (best >= 0)
		it->sel = best;
}

/* A black and white display: WRP's one menu keeps only its lines of 2
 * colors (2p, 2d, 2n). They say what WRP dithers. */
static void only2(it)
Item *it;
{
	Opt *o = &opts[it->opt];
	int j, n = 0;

	for (j = 0; j < it->nopt; ++j)
		if (o[j].dis || pg_atoin(o[j].val) == 2) {
			o[n].val = o[j].val;
			o[n].text = o[j].text;
			o[n].dis = o[j].dis;
			++n;
		}
	it->nopt = n;
}

/* Is it in WRP's form, with a name? */
static int wrpitem(it)
Item *it;
{
	return it->form >= 0 && it->form < MAXFORM && pg_wrpf[it->form] &&
		it->name != 0;
}

/* WRP's word for what has the keyboard on the page (kb, /keys) */
int pg_fkind(s)
char *s;
{
	if (s && strieq(s, "text"))
		return F_TEXT;
	if (s && strieq(s, "password"))
		return F_PASS;
	return F_NONE;
}

/* A new page: find WRP's form (it has a url and a w field), and hide
 * the settings Archaic sets, each with its one-letter label. With a WRP
 * that takes keys as they are typed (kb), also K, Bs and Rt. */
void pg_wrpforms()
{
	Item *it;
	int f, i, n;

	for (f = 0; f < nforms && f < MAXFORM; ++f) {
		for (n = i = 0; i < nitems; ++i) {
			it = &items[i];
			if (it->form == f && it->name &&
				(strieq(it->name, "url") || strieq(it->name, "w")))
				++n;
		}
		pg_wrpf[f] = n >= 2;
	}
	for (i = 0; i < nitems; ++i) {
		it = &items[i];
		if (!pg_ours(it))
			continue;
		it->type = I_HIDDEN;
		if (i > 0 && it[-1].type == I_TEXT && it[-1].form == it->form &&
			strieq(it[-1].text, it->name))
			it[-1].type = I_HIDDEN;	/* no name: not sent */
	}
	for (i = 0; !pg_allset && i < nitems; ++i)
		if (pg_iscmenu(&items[i])) {
			if (!pg_cmenu)
				only2(&items[i]);
			setcol(&items[i]);
		}
	/* kb: keys go to the page as they are typed. K, Bs and Rt go. */
	pg_direct = 0;
	pg_pfoc = F_NONE;
	pg_kecho[0] = 0;
	for (i = 0; i < nitems; ++i) {
		it = &items[i];
		if (it->type == I_HIDDEN && wrpitem(it) && strieq(it->name, "kb")) {
			pg_direct = 1;
			pg_pfoc = pg_fkind(it->val);
		}
	}
	for (i = 0; pg_direct && i < nitems; ++i) {
		it = &items[i];
		if (!wrpitem(it))
			continue;
		if (it->type == I_FIELD && strieq(it->name, "k")) {
			it->type = I_HIDDEN;	/* still sent: the keys with Return */
			if (i > 0 && it[-1].type == I_TEXT &&
				it[-1].form == it->form && strieq(it[-1].text, "k"))
				it[-1].type = I_HIDDEN;
		} else if (it->type == I_BUTTON && strieq(it->name, "Fn") &&
			it->text && (strieq(it->text, "Bs") || strieq(it->text, "Rt"))) {
			it->type = I_HIDDEN;
			it->name = 0;		/* not sent */
		}
	}
#ifdef LIVE
	/* lv: this WRP tells what changes on the page (livework). The field
	 * is after WRP's Re: in its place goes a button, live updates on
	 * or off. It is not sent: WRP only answers, and needs no word. */
	pg_lbtn = -1;
	for (i = 0; i < nitems; ++i) {
		it = &items[i];
		if (it->type == I_HIDDEN && wrpitem(it) && strieq(it->name, "lv")) {
			it->type = I_BUTTON;
			it->text = lvtext;
			pg_lbtn = i;
			break;
		}
	}
#endif
#ifdef DRAG
	/* lv is 2: this WRP also takes mouse events, for a drag */
	pg_mcan = pg_lbtn >= 0 && pg_atoin(items[pg_lbtn].val) >= 2;
#endif
}

/* The size of WRP's next picture: as wide as the window, and as high as
 * the part of it under the form. The picture comes after the form, where
 * the first thing after the form is now. */
void pg_picsize(w, h)
int *w, *h;
{
	int i, last = -1, y = doch;

	for (i = 0; i < nitems; ++i)
		if (items[i].form >= 0)
			last = i;
	for (i = last + 1; i < nitems; ++i)
		if (items[i].w > 0 && items[i].h > 0) {
			y = items[i].y;
			break;
		}
	*w = pg_vieww - 2 * M;
#ifdef REMOTE
	*w &= ~31;		/* whole 32-bit words: the terminal's bitmap */
#endif
	*h = pg_viewh - y - M;
	if (*h < 50)
		*h = 50;
}
