/* main.c - Archaic: the loads, the mouse and the keys. page.c has the
 * page on the screen.
 *
 *	archaic [=WxH+X+Y] [-a] [-c n] [-f fmt] [-t] [-v] [-o file]
 *		[-s script] [-r n] [-l n] [-u] [-n] [--version] [--help] [url]
 *
 * url		WRP's address: host:port or http://host:port/
 *		(default $WRP, else the one typed in the window before
 *		(wrpfile), else DEFURL)
 * =WxH+X+Y	window size and place (or -g WxH+X+Y)
 * -a		show WRP's M, T and C menus (mode, picture type, colors)
 * -c n		start with pictures of n colors (2 to 256), not as many
 *		as the display shows (g_colors; 216 for a colormap of
 *		256; WRP's own, 216n by default, for millions). With -t:
 *		as if the display showed n
 * -f fmt	gif: ask WRP for GIFs only. abm (as without -f): WRP may
 *		send its black and white pictures as ABM (see pic.c). To
 *		compare the two on a computer
 * -t		test: no window; print the page and its pictures
 * -v		status messages to stderr too
 * -o file	at the end, write the first picture: PBM, or PPM if it
 *		has colors
 * -s script	act out a script, then quit: characters are keys, ~ is
 *		Return, @x,y; is a click, % waits 2 seconds. A load that a
 *		key or click starts ends before the script goes on (so do
 *		the slices of the tall picture that a scroll needs).
 * -r n		keys typed straight into the page: WRP's picture again
 *		after n seconds with no keys (default RDEF), 0 never
 *		(refresh). Not where the display has no clock
 * -l n		live updates: the parts of WRP's picture that change come
 *		by themselves (livework). 1 (default) or 0: none
 * -u		update: ask WRP for a newer Archaic and install it (see
 *		update.c), then quit. No window
 * -n		no updates. Without it, Archaic asks WRP once a run, when
 *		WRP's first page is here (not with -t or -s)
 * --version	print the version (and the system, see SYSID), then quit
 * --help	print all the options, short (showhelp), then quit
 *
 * Keys: Tab next field, Return sends the form, Backspace, Ctrl-U clears
 * the field, Esc stops a load. Space and b scroll a window when no field
 * has the keyboard, so does the right mouse button. The displays send
 * E_SCROLL for the wheel, the arrows, Page Up and Page Down, and for the
 * system's scroll bar (g_sbar). Where the system has none, Archaic draws
 * its own (pg_drawbar). Ctrl-Q quits.
 *
 * Keys straight to the web page: a WRP with kb in its form (what has
 * the keyboard on the page) takes keys at /keys, as they are typed, with
 * no new picture. Then K, Bs and Rt are hidden, and the keys that no
 * field of Archaic's takes go to the page (pagekey): letters, Backspace,
 * Tab in groups to /keys (sendkeys), Return with WRP's form for the new
 * picture. The status line shows the box's text (a password as stars).
 * Space and b scroll while no box on the page has the keyboard. After a
 * load, the keys go to the page, not to the address box. After -r
 * seconds with no keys, the picture comes again (refresh). A bar beside
 * the box's text counts the seconds down.
 *
 * With an older WRP, WRP's K field: its text goes to the web page as keys
 * when the form is sent. WRP's Bs and Rt buttons (Backspace, Return) send
 * that key to the page; with text in K, Archaic sends the text and then
 * the key, as keys (WRP alone would send only the button's key). WRP's
 * url field has a clear button (x) at its right end. While Archaic loads
 * what the user asked for, a spinner turns at the left end of the status
 * line.
 *
 * No WRP: the box in the middle of the empty window has WRP's address in
 * a field, and the user can type another one (boxkey). When WRP answers
 * there, Archaic keeps the address in a file for its next start (keepwrp).
 *
 * WRP's errors: WRP answers with a page that has its form. An answer
 * from it with no form is an error, like "Unable to find map" (WRP made
 * a new picture since, and forgot the map of the old one). WRP's page
 * then stays, with the error on the status line, so its buttons (back)
 * still work. After a click on an old picture, Archaic gets WRP's new
 * one at once (St). While WRP's next page comes, a click on the old
 * picture does nothing: its map is about to go.
 *
 * A new window width: once the size has stayed the same for 0.4 s,
 * Archaic sends WRP's form with St and the new width, so WRP makes the
 * picture again, as wide as the window (St: the page is not loaded
 * again). The frame keeps its place on the page, in proportion.
 *
 * WRP's form: Archaic sets WRP's settings itself and does not show them.
 * W and H: the picture fills the window. M, T: ISMAP, GIF (with -a, the
 * menus for M, T and C are shown and used). C, the colors: on a display
 * that shows colors, WRP's C menu stays, set to the display's colors (or
 * the nearest it has, or to -c's); a new choice there sends the form at
 * once, with St, so that WRP takes the picture again in those colors.
 * On a black and white display, C is hidden: 2, or -c's. D (what WRP
 * dithers in a black and white picture: all, only photos, or nothing; a
 * WRP of November 2026 has it) stays too, and a new choice there also
 * sends the form at once. SL=1: a WRP that knows it sends a picture of
 * the whole page (the tall picture, below), and leaves out its Up and Dn
 * buttons. WRP's buttons (Bk, St, Re, Up,
 * Dn, Bs, Rt) are drawn as pictures: see icons[].
 */
#include "archaic.h"
#include "page.h"

#ifdef NOPROTO
char *getenv();
#ifdef LIVE
char *malloc();
#endif
void free();
#else
#include <stdlib.h>
#endif

int stop;		/* end the load that is running */
char ident[] = IDENT;	/* "@(#)Archaic 0.10": VERSION is in it */

static int nimgs;
static char BIGTAB base[MAXURL];	/* this page's URL */
static long sbase, ssize;	/* where the slices start, how high */
static int sdir = 1;		/* the last scroll: 1 down, -1 up */
static int sstop;		/* Esc or an error: no slices until a scroll */
static int quiet;		/* getting a slice the user did not ask for */
static char BIGTAB surl[MAXURL];	/* a slice's address */
static char BIGTAB spage[MAXURL];	/* the address WRP showed before */
static char ssave[200];		/* the status line before a slice */

static int bticks;		/* waits of 1/10 s since it was pressed */
static int bpx, bpy;		/* the pointer while it is held */
static int by0, bgrab;		/* B_DRAG: the row pressed, its row in the elevator */
static long bpos0;		/* B_DRAG: the page's place then */
static long lbytes;		/* the bytes of this page so far */
static char emsg[200];		/* openerr()'s */
static int loading, quit, pending, pendpost;
static long dcolors;		/* the colors the display shows (g_colors) */
static int copt;		/* -c's colors, or 0 */
static int idepth = 1;		/* the pictures' pixels: 1 or 8 bits */
/* The pictures' types (see pic.c). WRP can send a picture in a type that
 * is fast to decode (ABM; in colors AB8), or in one that is small and
 * slow to decode (ABM3; in colors the GIF, when it is the smaller one).
 * Which of them is on the screen first depends on this computer's CPU
 * and on its line, and Archaic knows neither. So it times its pictures
 * (the ones that are not drawn while they come), from the answer's
 * header until the last row is there, and asks for the kind that is
 * faster here: see choice(). -f sets one type, with no choice. */
#define F_AUTO 0		/* -f: none: Archaic chooses */
#define F_GIF 1			/* only GIFs */
#define F_ABM 2			/* ABM; in colors GIFs (as Archaic 0.11) */
#define F_AB3 3			/* ABM3; in colors GIFs */
#define F_AB8 4			/* AB8, and ABM */
#define F_SMALL 5		/* for each picture, the smallest type */
static int fopt;
static char acc[100];		/* http_accept, as setaccept() makes it */
#define NTRY 2			/* pictures of a kind before it is judged, */
#define NTRYMAX 6		/*  and at most, with a clock too coarse to tell */
#define GAP0 8			/* pictures until the other kind is tried */
#define GAPMAX 256		/*  again: twice as many each time, up to this; */
#define GAPCLEAR 64		/*  at least this when it took 2 times as long */
static Choice chs[2];		/* [0] black and white, [1] colors */
static int ahead;		/* the picture asked for is not drawn while it
				 * comes (a slice ahead, the test): see askkind() */
/* the two kinds' names for the user: [black and white or colors][kind] */
static char *kindname[2][2] = { { "ABM", "ABM3" }, { "AB8", "GIF or AB8" } };
/* The picture test: at its start Archaic gets a test picture from WRP in
 * each kind, and times them (pictest()). WRP's log gets a note of what
 * the test and the trials do (http_note). */
static int ptest = 3;		/* the test is still to do: tries left */
static int intest, tstop;	/* it runs; a scroll stopped it */
static int wrptest;		/* this WRP has the test: it takes a note alone */
static char pnote[220];		/* the note that waits */
static int notenow;		/* send it after this picture */
static int oldpic;		/* WRP's next page comes: the picture shown is old */
static int pclick;		/* the pending load is a click on WRP's picture */
static char *note;		/* the next load's last status line, or 0 */
static int resz;		/* the window's width changed: a new picture comes */
static long rest;		/* g_ms() at that change */
static int pwide;		/* the pending load is that new picture */
static char num[16];
static char BIGTAB pendurl[MAXURL], BIGTAB pendbody[MAXURL];
static char BIGTAB lurl[MAXURL], BIGTAB lbody[MAXURL];
static char *script, *pbm;
static int updon = 3;		/* the update: tries left (-n: 0); see autoupd */
static char BIGTAB wrpu[MAXURL];	/* WRP's address: http://host:port/ */
static char BIGTAB boxval[MAXVAL];	/* and as the box's field has it */
static int newwrp;		/* the user typed it: to be kept (keepwrp) */
static char *prog;		/* the program, as it was started (argv[0]) */
static long t0;
static char BIGTAB u[MAXURL], BIGTAB q[MAXURL];
static char BIGTAB page[MAXPAGE + 1];
/* Keys straight to the web page, as they are typed: WRP's form has kb
 * (what has the keyboard on the page), and WRP takes keys at /keys with
 * no new picture. See pagekey. */
#define KMAX 120		/* keys that wait for WRP, at most */
static char kbuf[KMAX + 1];	/* keys for the page, not sent yet */
static int kn;
static int kbusy;		/* keys on their way to WRP */
static int prefr;		/* the pending load is that new picture */
#ifdef LIVE
/* Live updates: the parts of WRP's picture that changed since Archaic got
 * them. See livework. LIVE (archaic.h): not on every system. */
#define LBUF 32768L		/* a rectangle's rows unpacked, at most (WRP's liveRectMax) */
#define LMAGIC 0x41425531L	/* an answer starts with "ABU1" */
#define LSLOW 20000L		/* an update that took more ms: no more of them */
static int inlive;		/* a question about changes is out: 1 it waits
				 * at WRP, 2 its answer comes */
static long lk0, lk1;		/* the slices it asks about */
static int livenew;		/* new pictures that WRP's "page new" got,
				 * since the user did something */
static int plive;		/* the pending load is such a picture */
static unsigned char *lbuf;	/* a rectangle's rows */
static int lvagain;		/* slices that an answer made Archaic get
				 * again, and that are still to come */
#endif
#ifdef DRAG
/* A drag on WRP's picture: see mousereq. DRAG (archaic.h): not on every
 * system. */
#define MSLOP 4			/* the pointer went this far with the button
				 * down: a drag, not a click */
#define MWAIT 150		/* ms that WRP waits for a change, when Archaic
				 * asks what the mouse events changed */
static int mst;			/* the left button is down on WRP's picture: 1 a
				 * click, when it goes up there; 2 a drag */
static int mx0, my0;		/* where it went down: in the window, */
static int mpx;			/*  and in the picture */
static long mpy;
static int mlx;			/* the last event's place in the picture */
static long mly;
static char mq[160];		/* the events that wait for WRP: d100,200m150,220 */
static int mqm = -1;		/* where the last of them starts, if it is a
				 * move: the next move takes its place */
static int mqnow;		/* a press or a release is in them: they go at once */
static int mturn;		/* events went, and Archaic did not ask what
				 * changed since */
static int mshort;		/* the question that is out is that one: WRP
				 * answers it after MWAIT at the latest */
#endif

#ifdef LIVE
/* The button for the live updates: off, or on. On also for a page that
 * had none (Esc, or an update that was bad or too slow): they start
 * again. Off: Archaic does not ask WRP what changed, and WRP then does
 * no work for it. WRP is not told. */
static void livetoggle()
{
	if (pg_lopt && !pg_loff) {
		pg_lopt = 0;
		if (inlive)		/* the question that waits at WRP ends */
			stop = 1;
		say("Live updates are off");
	} else {
		pg_lopt = 1;
		pg_loff = livenew = 0;
		say("Live updates are on");
	}
	pg_liveshow();
}
#endif

/* the item at page position x, y, or -1 */
static int hit(x, y)
int x, y;
{
	Item *it;
	int i;

	for (i = 0; i < nitems; ++i) {
		it = &items[i];
		if (it->w > 0 && it->h > 0 && it->type != I_BR &&
			it->type != I_PARA && x >= it->x && x < it->x + it->w &&
			y >= it->y && y < it->y + it->h)
			return i;
	}
	return -1;
}

static void setfocus(i)
int i;
{
	int old = pg_focus;

	pg_focus = i;
	pg_drawone(old);
	pg_drawone(i);
}

static void nextfield()
{
	int i, j;

	for (j = 1; j <= nitems; ++j) {
		i = (pg_focus + j) % nitems;
		if (i >= 0 && items[i].type == I_FIELD) {
			setfocus(i);
			return;
		}
	}
}

/* load url next (post: form data to send, or 0) */
static void go(url, post)
char *url, *post;
{
	url_join(base, url, pendurl);
	pclick = pwide = prefr = 0;
#ifdef LIVE
	plive = 0;
#endif
#ifdef DRAG
	mst = mqnow = 0;	/* a drag ends: WRP lets the button go by itself */
	mq[0] = 0;
	mqm = -1;
#endif
	pendpost = post != 0;
	if (post)
		scopy(pendbody, post, MAXURL);
	pending = 1;
	stop = 1;
}

static void addq(name, val)
char *name, *val;
{
	int n = pg_len(q);

	if (n > 0 && n < MAXURL - 1) {
		q[n++] = '&';
		q[n] = 0;
	}
	url_enc(q, name);
	n = pg_len(q);
	if (n < MAXURL - 1) {
		q[n++] = '=';
		q[n] = 0;
	}
	url_enc(q, val ? val : pg_empty);
}

/* the key that WRP's button b sends to the page (Bs, Rt), else 0 */
static int fnkey(f, b)
int f, b;
{
	Item *it;

	if (b < 0 || f < 0 || f >= MAXFORM || !pg_wrpf[f])
		return 0;
	it = &items[b];
	if (it->type != I_BUTTON || !it->name || !strieq(it->name, "Fn") ||
		!it->text)
		return 0;
	return strieq(it->text, "Bs") ? '\b' : strieq(it->text, "Rt") ? '\r' : 0;
}

/* WRP's K field in form f, if it has text */
static int iskeys(it, f)
Item *it;
int f;
{
	return it->type == I_FIELD && it->form == f && it->name &&
		strieq(it->name, "k") && it->val && it->val[0];
}

/* send form f, with button b (-1: Return in a field) */
static void submit(f, b)
int f, b;
{
	static char kv[MAXVAL + 2];
	Item *it;
	int i, n, w, h, kb;

	if (f < 0 || f >= nforms)
		return;
	/* WRP's Bs or Rt with text in K: WRP would send only the button's
	 * key, so send the text and then that key, as keys */
	kb = fnkey(f, b);
	for (i = 0; kb && i < nitems && !iskeys(&items[i], f); ++i)
		;
	if (i == nitems)
		kb = 0;
	q[0] = 0;
	for (i = 0; i < nitems; ++i) {
		it = &items[i];
		if (it->form != f || !it->name || !it->name[0] || pg_ours(it))
			continue;
		if (kb && iskeys(it, f)) {
			scopy(kv, it->val, MAXVAL);
			n = pg_len(kv);
			kv[n] = kb;
			kv[n + 1] = 0;
			addq(it->name, kv);
		} else if (it->type == I_FIELD || it->type == I_HIDDEN)
			addq(it->name, it->val);
		else if (it->type == I_SELECT && it->sel >= 0)
			addq(it->name, opts[it->opt + it->sel].val);
		else if (it->type == I_BUTTON && i == b && !kb)
			addq(it->name, it->text);
	}
	if (f < MAXFORM && pg_wrpf[f]) {
		pg_picsize(&w, &h);
		sprintf(num, "%d", w);
		addq("w", num);
		sprintf(num, "%d", h);
		addq("h", num);
		addq("sl", "1");	/* the whole page, in slices */
		if (!pg_allset) {
			addq("m", "ismap");
			addq("t", "gif");
			for (i = 0; i < nitems; ++i)
				if (items[i].form == f && pg_iscmenu(&items[i]))
					break;
			if (i == nitems && !pg_wrpcol) {	/* no C menu: Archaic's colors */
				sprintf(num, "%d", pg_ncol);
				addq("c", num);
			}
		}
	}
	if (b >= 0) {
		pg_pressed = b;
		pg_drawone(b);
	}
	url_join(base, forms[f].action, u);
	if (forms[f].post)
		go(u, q);
	else {
		for (n = 0; u[n] && u[n] != '?'; ++n)
			;
		u[n] = 0;
		if (n < MAXURL - 2) {
			u[n] = '?';
			scopy(u + n + 1, q, MAXURL - n - 1);
		}
		go(u, (char *)0);
	}
}

/* scroll to place v of the page (see pg_curpos) */
/* rows y0 up to y1 of the page part, x up to x + w: the pixels move d
 * rows up (down if d < 0), and only the rows that come in are drawn. So
 * a scroll does not flicker, and needs less. 0 if the display did not
 * move them (g_copy): then all of it is drawn again. */
static int shift(x, w, y0, y1, d)
int x, w, y0, y1, d;
{
	int n = d < 0 ? -d : d;

	if (pg_headless)
		return 1;
	if (n == 0 || n >= y1 - y0 || w <= 0)
		return 0;
	if (d > 0) {
		if (!g_copy(x, y0 + n, w, y1 - y0 - n, -n))
			return 0;
		pg_redraw(x, y1 - n, w, n);
	} else {
		if (!g_copy(x, y0, w, y1 - y0 - n, n))
			return 0;
		pg_redraw(x, y0, w, n);
	}
	pg_showbar();
	g_flush();
	return 1;
}

static int sneed();
#ifdef LIVE
static long sk();
#endif

static void scrollto(v)
long v;
{
	Item *it;
	long r, ooy = pg_oy, m = pg_maxpos();
	int otop = pg_top, opop = pg_popup, a, b, w;

	if (v > m)
		v = m;
	if (v < 0)
		v = 0;
	if (v != pg_curpos()) {
		sdir = v > pg_curpos() ? 1 : -1;
		sstop = 0;
	}
	if (pg_tall >= 0) {
		r = items[pg_tall].ih - items[pg_tall].h;
		pg_oy = v < r ? v : r;
		v -= pg_oy;
	}
	pg_top = (int)v;
	if (pg_top == otop && pg_oy == ooy)
		return;
	if (intest && sneed())		/* the frame waits for a slice: */
		stop = tstop = 1;	/*  the picture test comes later */
#ifdef LIVE
	/* other slices in the frame: the question about changes is for them */
	if (inlive && pg_tall >= 0 && (sk(pg_oy) != lk0 ||
		sk(pg_oy + items[pg_tall].h - 1) != lk1))
		stop = 1;
#endif
	pg_popup = -1;
	if (pg_top == otop && opop < 0) {	/* only the frame changed */
		it = &items[pg_tall];
		a = it->y - pg_top;
		b = a + it->h;
		if (a < 0)
			a = 0;
		if (b > pg_viewh)
			b = pg_viewh;
		w = it->x + it->w > pg_vieww ? pg_vieww - it->x : it->w;
		r = pg_oy - ooy;		/* a long jump may not fit an int */
		r = r > 32000L ? 32000L : r < -32000L ? -32000L : r;
		if (!shift(it->x, w, a, b, (int)r))
			pg_redraw(0, a, pg_winw, b - a);
	} else if (pg_oy == ooy && opop < 0) {	/* only the page moved */
		if (!shift(0, pg_vieww, 0, pg_viewh, pg_top - otop))
			pg_redraw(0, 0, pg_winw, pg_viewh);
	} else
		pg_redraw(0, 0, pg_winw, pg_viewh);
}

/* scroll d pixels, down if d > 0 */
static void scroll(d)
int d;
{
	if (d == 0)
		return;
	sdir = d > 0 ? 1 : -1;
	sstop = 0;
	scrollto(pg_curpos() + d);
}

/* a window's worth of scrolling: the frame (or the window) less 2 lines */
static int pagestep()
{
	int n = (pg_tall >= 0 ? items[pg_tall].h : pg_viewh) - 2 * pg_fh;

	return n > pg_fh ? n : pg_fh;
}

/* a quarter of the frame (or the page part): a step of the wheel, an arrow */
static int stepsize()
{
	return (pg_tall >= 0 ? items[pg_tall].h : pg_viewh) / 4;
}

/* the part of Archaic's scroll bar at row y */
static int barpart(y)
int y;
{
	int a, b, ey, eh;

	if (y < SBH)
		return B_UP;
	if (y >= pg_viewh - SBH)
		return B_DN;
	if (!pg_barpos(&a, &b, &ey, &eh))
		return 0;
	if (y < ey)
		return B_PGUP;
	if (y >= ey + eh)
		return B_PGDN;
	return B_DRAG;
}

/* what part p of the bar does, once */
static void baract(p)
int p;
{
	if (p == B_UP)
		scroll(-stepsize());
	else if (p == B_DN)
		scroll(stepsize());
	else if (p == B_PGUP)
		scroll(-pagestep());
	else if (p == B_PGDN)
		scroll(pagestep());
}

/* the elevator taken to row y: the page to the place it shows */
static void drag(y)
int y;
{
	int a, b, ey, eh;

	if (!pg_barpos(&a, &b, &ey, &eh) || b - a - eh <= 0)
		return;
	if (y == by0)
		scrollto(bpos0);
	else
		scrollto((long)(y - bgrab - a) * pg_maxpos() / (b - a - eh));
}

/* a button pressed on the bar at x, y */
static void barpress(x, y)
int x, y;
{
	int a, b, ey, eh;

	pg_bpart = barpart(y);
	bticks = 0;
#ifdef LIVE
	if (inlive)		/* the main loop repeats a part held down */
		stop = 1;
#endif
	bpx = x;
	bpy = by0 = y;
	if (pg_bpart == B_DRAG) {
		pg_barpos(&a, &b, &ey, &eh);
		bgrab = y - ey;
		bpos0 = pg_curpos();
	} else
		baract(pg_bpart);
	pg_drawbar();
	g_flush();
}

/* the button let go at row y. A display with no E_MOVE (X10) moves the
 * elevator only here, as GEM did. */
static void barup(y)
int y;
{
	if (pg_bpart == B_DRAG)
		drag(y);
	pg_bpart = 0;
	pg_drawbar();
	g_flush();
}

/* a part of the bar held down 1/10 s more: after 4/10 s, the arrows and
 * the shaft do it again, while the pointer stays on them */
static void bartick()
{
	if (pg_bpart == B_DRAG || ++bticks < 4)
		return;
	if (bpx >= pg_vieww && bpx < pg_winw && barpart(bpy) == pg_bpart)
		baract(pg_bpart);
}

/* h rows of w pixels, or as many as one block of memory holds */
static long maxrows(w, h)
int w;
long h;
{
#ifdef SLICEMAX
	long b = idepth == 8 ? w : (w + 7) / 8;

	if (b > 0 && h > SLICEMAX / b)
		h = SLICEMAX / b;
#endif
	return h;
}

/* after a layout: keep pg_oy inside the picture; when the frame's height
 * changed, slices of the new height, one starting at the top of the frame */
static void tallfix()
{
	Item *it;
	long h;

	if (pg_tall < 0)
		return;
	it = &items[pg_tall];
	if (pg_oy > it->ih - it->h)
		pg_oy = it->ih - it->h;
	if (pg_oy < 0)
		pg_oy = 0;
	h = maxrows(it->iw, (long)it->h);
	if (ssize != h) {
		ssize = h;
		sbase = pg_oy % ssize;
	}
}

/* the status line while keys go to the page: the end of the box's text,
 * as WRP said and with the keys typed since (a password as stars). Not
 * with live updates: the picture shows the typed text by itself. */
static void showkeys()
{
	long t = g_ms();

#ifdef LIVE
	if (pg_livecan())
		return;
#endif
	sprintf(pg_msg, "%s: %s_", pg_pfoc == F_TEXT ? "Keys" : pg_pfoc == F_PASS ?
		"Password" : "Keys to the page", pg_kecho);
	pg_plen = 0;
	pg_kwait = pg_refreshon(t) ? pg_waitleft(t) : -1;
	pg_pinfo = 0;
	scopy(pg_sline, pg_msg, (int)sizeof pg_sline);
	pg_showstatus();
}

/* key k is on its way to the page: the status line shows it */
static void echo(k)
int k;
{
	int i, n = pg_len(pg_kecho);

	if (k == '\r') {		/* the form goes: a new page comes */
		pg_kecho[0] = 0;
		return;
	}
	if (k == '\t') {		/* the next box: WRP says which */
		pg_kecho[0] = 0;
		pg_pfoc = F_ANY;
	} else if (k == '\b') {
		if (n > 0)
			pg_kecho[n - 1] = 0;
	} else {
		if (n >= (int)sizeof pg_kecho - 1) {
			for (i = 1; i < n; ++i)
				pg_kecho[i - 1] = pg_kecho[i];
			--n;
		}
		pg_kecho[n] = pg_pfoc == F_TEXT || pg_pfoc == F_NONE ? k : '*';
		pg_kecho[n + 1] = 0;
	}
	showkeys();
}

/* A key for the web page, with a WRP that takes keys as they are typed:
 * 1 if it goes there. Letters, Backspace and Tab go to WRP's /keys in
 * groups, with no new picture (sendkeys). Return goes with WRP's form,
 * for the new picture. Space and b scroll the frame while no box on the
 * page has the keyboard and no keys wait; the other control keys and
 * the arrows (E_SCROLL) stay here. */
static int pagekey(k)
int k;
{
	if (k == '\n')
		k = '\r';
	else if (k == 0177)
		k = '\b';
	if ((k == ' ' || k == 'b') && pg_pfoc == F_NONE && kn == 0 && !kbusy)
		return 0;
	if (k != '\r' && k != '\b' && k != '\t' && (k < ' ' || k > 0377))
		return 0;
	if (kn >= KMAX) {
		say("Too many keys at once: wait for WRP");
		return 1;
	}
	kbuf[kn++] = k;
#ifdef LIVE
	if (inlive)		/* the keys go first: then WRP is asked again */
		stop = 1;
#endif
	if (k != '\r') {	/* Return: a new picture comes anyway */
		pg_rdue = 1;
		pg_klast = g_ms();
	}
	echo(k);
	return 1;
}

/* key k goes into field it: 1 if its text is another one now */
static int edit(it, k)
Item *it;
int k;
{
	int n = pg_len(it->val);

	if (k == '\b' || k == 0177) {
		if (n == 0)
			return 0;
		it->val[n - 1] = 0;
	} else if (k == 'U' - 64)
		it->val[0] = 0;
	else if (k >= ' ' && k < 0400 && n < MAXVAL - 1) {
		it->val[n] = k;
		it->val[n + 1] = 0;
	} else
		return 0;
	return 1;
}

/* 1 if x, y of the window is on the clear button of field it */
static int onclear(it, x, y)
Item *it;
int x, y;
{
	y += pg_top;
	return pg_isurl(it) && it->val[0] && x >= it->x + it->w - 2 - PAD - XW &&
		x < it->x + it->w && y >= it->y && y < it->y + it->h;
}

/* WRP is at s: host:port or http://host:port/. The box's field shows it
 * with no http://, and always with its port. */
static void setwrp(s)
char *s;
{
	int i, n;

	wrpu[0] = 0;
	for (i = 0; s[i] && s[i] != '/' && !(s[i] == ':' && s[i + 1] == '/'); ++i)
		;
	if (s[i] != ':')		/* no scheme */
		scopy(wrpu, "http://", MAXURL);
	n = pg_len(wrpu);
	scopy(wrpu + n, s, MAXURL - n);
	for (i = 7; wrpu[i] && wrpu[i] != '/'; ++i)
		;
	if (!wrpu[i])
		scopy(wrpu + i, "/", MAXURL - i);
	scopy(base, wrpu, MAXURL);

	pg_nbit.val = boxval;
	if (!strnieq(wrpu, "http://", 7)) {
		scopy(boxval, wrpu, MAXVAL);
		return;
	}
	for (n = 0, i = 7; wrpu[i] && wrpu[i] != '/' && n < MAXVAL - 10; ++i)
		boxval[n++] = wrpu[i];
	boxval[n] = 0;
	for (i = 0; i < n && boxval[i] != ':'; ++i)
		;
	if (i == n)
		scopy(boxval + n, ":80", MAXVAL - n);
	for (i = 7; wrpu[i] && wrpu[i] != '/'; ++i)
		;
	if (wrpu[i] && wrpu[i + 1])	/* more than the / after the host */
		scopy(boxval + pg_len(boxval), wrpu + i, MAXVAL - pg_len(boxval));
}

/* WRP's start page, asked for as the next ones: its C menu (WRP shows it
 * for GIF), and no Up and Dn (slices) */
static void gowrp()
{
	int i;

	scopy(u, wrpu, MAXURL);
	for (i = 7; u[i] && u[i] != '/'; ++i)
		;
	if (!pg_allset && u[i] == '/' && !u[i + 1] && i < MAXURL - 50) {
		if (pg_wrpcol)
			sprintf(u + i + 1, "?m=ismap&t=gif&sl=1");
		else
			sprintf(u + i + 1, "?m=ismap&t=gif&c=%d&sl=1", pg_ncol);
	}
	go(u, (char *)0);
}

/* Return in the box: WRP is at the address in its field. With no port,
 * it is WRP's default one. */
static void boxgo()
{
	int i, n;

	for (i = 0; boxval[i] == ' '; ++i)
		;
	for (n = 0; boxval[i] > ' ' && n < MAXVAL - 1; ++i)
		q[n++] = boxval[i];
	q[n] = 0;
	if (n == 0)
		return;
	for (i = strnieq(q, "http://", 7) ? 7 : 0; q[i] && q[i] != ':' &&
		q[i] != '/'; ++i)
		;
	if (q[i] != ':') {		/* host, or host/... */
		scopy(u, q + i, MAXURL);
		scopy(q + i, WRPPORT, 10);
		scopy(q + pg_len(q), u, MAXURL - pg_len(q));
	}
	scopy(u, wrpu, MAXURL);
	setwrp(q);
	if (!pg_same(u, wrpu))
		newwrp = 1;
	gowrp();
}

/* The box's field has another text. An address that Archaic still tries
 * is not the one the user wants: the load ends. */
static void boxnew()
{
	pg_boxfield();
	if (loading) {
		stop = 1;
		say("Stopping");
	}
}

/* a key while the window has no page: it is for the box */
static void boxkey(k)
int k;
{
	if (k == '\r' || k == '\n')
		boxgo();
	else if (edit(&pg_nbit, k))
		boxnew();
}

static void key(k)
int k;
{
	Item *it;

	if (k == 'Q' - 64) {			/* Ctrl-Q */
		quit = stop = 1;
		return;
	}
	if (pg_popup >= 0) {
		pg_closepop();
		return;
	}
	if (k == 033) {
#ifdef LIVE
		if (inlive && (inlive == 2 || pg_focus < 0)) {
			pg_loff = stop = 1;	/* until the next page, or the button */
			say("Live updates are off for this page");
			pg_liveshow();
		} else
#endif
		if (loading) {
			stop = 1;
			say("Stopping");
		} else
			setfocus(-1);
		return;
	}
	if (nitems == 0) {
		boxkey(k);
		return;
	}
	if (k == '\t' && pg_direct && pg_focus >= 0) {
		setfocus(-1);		/* out of the address box: to the page */
		return;
	}
	if (k == '\t' && !pg_direct) {
		nextfield();
		return;
	}
	if (pg_focus < 0) {
		if (pg_direct && pagekey(k))
			;
		else if (k == ' ' || k == 'F' - 64)
			scroll(pagestep());
		else if (k == 'b' || k == 'B' - 64)
			scroll(-pagestep());
		return;
	}
	it = &items[pg_focus];
	if (k == '\r' || k == '\n')
		submit(it->form, -1);
	else if (edit(it, k))
		pg_drawone(pg_focus);
}

/* WRP's form on this page, or -1 */
static int wrpform()
{
	int f;

	for (f = 0; f < nforms && f < MAXFORM; ++f)
		if (pg_wrpf[f])
			return f;
	return -1;
}

/* WRP's St (stop) button in form f, or -1. WRP takes a new picture of
 * the page as it is for St, and does not load the page again. */
static int stbutton(f)
int f;
{
	Item *b;
	int i;

	for (i = 0; i < nitems; ++i) {
		b = &items[i];
		if (b->type == I_BUTTON && b->form == f && b->name &&
			strieq(b->name, "Fn") && b->text && strieq(b->text, "St"))
			return i;
	}
	return -1;
}

/* a new choice in WRP's C menu: send the form now, with St, so that WRP
 * takes the picture again in those colors (and that dither). The next
 * pages keep the line. */
static void newsums();

static void newcol(it)
Item *it;
{
	char *v = opts[it->opt + it->sel].val;
	int i;

	pg_ncol = pg_atoin(v);
	if (pg_ncol < 2 || pg_ncol > 256)
		pg_ncol = pg_ncol < 2 ? 2 : 256;
	for (i = 0; v && v[i] && i < (int)sizeof(pg_cval) - 1; ++i)
		pg_cval[i] = v[i];
	pg_cval[i] = 0;
	newsums();
	submit(it->form, stbutton(it->form));
}

#ifdef DRAG
/* A drag on WRP's picture goes to the page: the left button goes down
 * on the picture, the pointer moves, the button goes up. WRP does the
 * same on the page as a hand's (its mouse.go): a map moves with it, a
 * slider slides. WRP makes no new picture for that: what the page then
 * shows comes with the live updates (livework). So a drag needs them,
 * and a WRP that says it takes mouse events (lv is 2).
 *
 * A press on the picture is then no click yet. It is one when the
 * button goes up near the same place (MSLOP): WRP's image map, as
 * before. If the pointer goes farther first, it is a drag: "d" where
 * the button went down, "m" where the pointer is now (only its last
 * place waits), "u" where the button goes up. They go to WRP as
 * GET picture?m=d100,200m150,220 (mousereq). A display that does not
 * tell where the pointer moves (x10.c, mgr.c) tells where the button
 * went up: that is a drag from the one place to the other.
 *
 * While the pointer moves, Archaic does in turn: send its place, ask
 * what that changed, draw the answer. Such a question says that WRP is
 * to wait MWAIT at most (w=): then the pointer's next place goes, also on
 * a page that does not change. So a move does not end that question. It
 * ends one that has no such limit (the pointer was still), and a press
 * and a release end any. */

/* Event c for WRP at x, row y of its picture: d the button went down, m
 * the pointer moved, u the button is up */
static void mput(c, x, y)
int c, x;
long y;
{
	int n;

	if (c != 'd' && mqm >= 0)
		mq[mqm] = 0;		/* only the pointer's last place counts */
	n = pg_len(mq);
	/* an event is 19 characters at most. A press and a move leave room
	 * for the release after them. */
	if (n > (int)sizeof mq - (c == 'u' ? 20 : 40))
		return;
	mqm = c == 'm' ? n : -1;
	if (c != 'm')
		mqnow = 1;
	sprintf(mq + n, "%c%d,%ld", c, x, y);
	mlx = x;
	mly = y;
	if (mqnow && inlive == 1)
		stop = 1;		/* the question that waits at WRP ends */
}

/* the pointer is at x, y of the window, with the button down on WRP's
 * picture */
static void mmove(x, y)
int x, y;
{
	int dx = x - mx0, dy = y - my0;

	if (pg_tall < 0) {
		mst = 0;
		return;
	}
	if (mst == 1) {
		if (dx > -MSLOP && dx < MSLOP && dy > -MSLOP && dy < MSLOP)
			return;
		mst = 2;		/* a drag, from where the button went down */
		mput('d', mpx, mpy);
	}
	mput('m', mpx + dx, mpy + dy);
}

/* the button is up at x, y of the window: the drag ends there. With no
 * drag that was a click: WRP's image map, as click() does it. */
static void mup(x, y)
int x, y;
{
	Item *it;
	int dx = x - mx0, dy = y - my0;

	if (pg_tall < 0)
		mst = 0;
	if (mst == 1 && (dx <= -MSLOP || dx >= MSLOP || dy <= -MSLOP ||
		dy >= MSLOP)) {
		mst = 2;		/* the display told no moves */
		mput('d', mpx, mpy);
	}
	if (mst == 2)
		mput('u', mpx + dx, mpy + dy);
	else if (mst == 1 && !oldpic && (it = &items[pg_tall])->href) {
		scopy(u, it->href, 1501);
		sprintf(u + pg_len(u), "?%d,%ld", mpx, mpy);
		go(u, (char *)0);
		pclick = 1;
	}
	mst = 0;
}

/* The events that wait go to WRP: GET picture?m=EVENTS. Its answer is
 * that of /keys (keysreq): what has the keyboard on the page now, and
 * "page new" if the picture is not the page's now (WRP's picture comes
 * again: St). Nothing shows on the status line. */
static void mousereq()
{
	static char BIGTAB mu[MAXURL];
	static char ans[200];
	char *p, *e;
	int c, f, i, m, r, newp = 0, nf = -1;

	mturn = 1;
	f = wrpform();
	i = 0;
	if (pg_tall >= 0 && f >= 0) {
		url_join(base, items[pg_tall].text, mu);
		for (i = 0; mu[i] && mu[i] != '?'; ++i)
			;
		c = mu[i] ? '&' : '?';
		i = pg_len(mu);
	}
	if (i <= 0 || i > MAXURL - (int)sizeof mq - 4) {	/* no picture to send them for */
		mst = mqnow = 0;
		mq[0] = 0;
		mqm = -1;
		return;
	}
	sprintf(mu + i, "%cm=%s", c, mq);
	if (pg_verbose)
		fprintf(stderr, "archaic: mouse: %s\n", mq);
	mqnow = 0;
	mq[0] = 0;
	mqm = -1;
	ui_what("");
	stop = 0;
	r = http_open(mu, (char *)0);
	if (r >= 0) {
		for (m = 0; m < (int)sizeof ans - 1 && (c = http_getc()) >= 0;)
			ans[m++] = c;
		ans[m] = 0;
		r = http_status;
		http_close();
	}
	http_madd(http_wire());		/* for the status line: see http_rate */
	if (stop)			/* something else goes first */
		return;
	if (r != 200 || !strnieq(http_type, "text/plain", 10)) {
		mst = 0;		/* WRP did not take them: no drag */
		return;
	}
	for (p = ans; *p; p = *e ? e + 1 : e) {
		for (e = p; *e && *e != LF; ++e)
			;
		m = e - p;
		if (m > 0 && p[m - 1] == '\r')
			--m;
		if (m >= 6 && strnieq(p, "focus ", 6)) {
			c = p[m];
			p[m] = 0;
			nf = pg_fkind(p + 6);
			p[m] = c;
		} else if (m == 8 && strnieq(p, "page new", 8))
			newp = 1;
	}
	if (nf >= 0)
		pg_pfoc = nf;
	livenew = 0;			/* the user did something */
	if (newp)
		submit(f, stbutton(f));
}
#endif

static void click(x, y, b)
int x, y, b;
{
	Item *it;
	int i, j, old;

	if (pg_popup >= 0) {
		i = pg_popup;
		it = &items[i];
		old = it->sel;
		if (x >= pg_px && x < pg_px + pg_pw && y > pg_py && y < pg_py + pg_ph - 1) {
			j = (y - pg_py - 1) / pg_prow;
			if (j >= 0 && j < it->nopt && !opts[it->opt + j].dis)
				it->sel = j;
		}
		pg_closepop();
		pg_drawone(i);
		if (it->sel != old && !pg_allset && pg_iscmenu(it))
			newcol(it);
		else if (it->sel != old && !pg_allset && pg_isdmenu(it))
			submit(it->form, stbutton(it->form));
		return;
	}
	if (y >= pg_viewh)
		return;
	if (nitems == 0) {
		if (pg_nbox && onclear(&pg_nbit, x, y)) {
			boxval[0] = 0;
			boxnew();
		}
		return;
	}
	if (pg_bar && x >= pg_vieww) {
		barpress(x, y);
		return;
	}
	if (b == 3) {
		scroll(y < pg_viewh / 2 ? -pagestep() : pagestep());
		return;
	}
	i = hit(x, y + pg_top);
	if (i < 0) {
		if (pg_focus >= 0)
			setfocus(-1);
		return;
	}
	it = &items[i];
	switch (it->type) {
	case I_FIELD:
		if (onclear(it, x, y))
			it->val[0] = 0;
		setfocus(i);
		break;
	case I_BUTTON:
#ifdef LIVE
		if (i == pg_lbtn) {
			livetoggle();
			break;
		}
#endif
		if (it->form >= 0)
			submit(it->form, i);
		break;
	case I_SELECT:
		if (it->nopt > 0)
			pg_openpop(i);
		break;
	case I_IMAGE:
		if (!it->href)
			break;
		if (it->ismap) {	/* the tall picture: rows of the whole page */
			if (oldpic)
				break;	/* WRP's next page comes: this map goes */
#ifdef DRAG
			/* a click, or a drag: when the button goes up (mup) */
			if (i == pg_tall && b == 1 && pg_mcan && pg_livecan()) {
				mst = 1;
				mx0 = x;
				my0 = y;
				mpx = x - it->x;
				mpy = y + pg_top - it->y + pg_oy;
				break;
			}
#endif
			/* no %.1500s: DEC C on VMS 5.5 prints nothing for
			 * a precision of 1023 or more */
			scopy(u, it->href, 1501);
			sprintf(u + pg_len(u), "?%d,%ld", x - it->x,
				y + pg_top - it->y + (i == pg_tall ? pg_oy : 0L));
			go(u, (char *)0);
			pclick = 1;
		} else
			go(it->href, (char *)0);
		break;
	case I_TEXT:
		if (it->href)
			go(it->href, (char *)0);
		break;
	}
}

static void event(e)
Event *e;
{
	switch (e->type) {
	case E_KEY:
		key(e->key);
		break;
	case E_DOWN:
		if (pg_bpart)		/* its E_UP did not come */
			barup(bpy);
#ifdef DRAG
		if (mst == 2)		/* the same: the drag ends where it was */
			mput('u', mlx, mly);
		mst = 0;
#endif
		click(e->x, e->y, e->key);
		break;
	case E_UP:
		if (pg_bpart)
			barup(e->y);
#ifdef DRAG
		if (mst)
			mup(e->x, e->y);
#endif
		break;
	case E_MOVE:
		bpx = e->x;
		bpy = e->y;
		if (pg_bpart == B_DRAG)
			drag(e->y);
#ifdef DRAG
		if (mst)
			mmove(e->x, e->y);
#endif
		break;
	case E_EXPOSE:
		pg_redraw(e->x, e->y, e->w, e->h);
		break;
	case E_SIZE:
		if (e->w == pg_winw && e->h == pg_winh)
			break;
#ifdef LIVE
		if (inlive)		/* the slices may be others now */
			stop = 1;
#endif
		if (e->w != pg_winw) {	/* WRP's picture again: see rewide */
			resz = 1;
			rest = g_ms();
		}
		pg_winw = e->w;
		pg_winh = e->h;
		pg_vieww = pg_bar ? pg_winw - SBW : pg_winw;
		pg_viewh = pg_winh - pg_fh - 3;
		pg_popup = -1;
		pg_layout();
		tallfix();
		if (pg_top > pg_maxtop())
			pg_top = pg_maxtop();
		if (pg_top < 0)
			pg_top = 0;
		pg_redraw(0, 0, pg_winw, pg_winh);
		break;
	case E_SCROLL:
		if (e->key == S_PAGE)
			scroll(e->y * pagestep());
		else if (e->key == S_STEP)
			scroll(e->y * stepsize());
		else if (e->key == S_TO)
			scrollto(e->y == (int)(~(unsigned)0 >> 1) ? pg_maxpos() :
				(long)e->y);	/* the largest: the end */
		else
			scroll(e->y);
		break;
	case E_QUIT:
		quit = stop = 1;
		break;
	}
}

#ifdef LIVE
/* headless.c: 1 while Archaic has nothing to do but wait for a change of
 * the page (livework): its commands may come */
int ui_idle()
{
	return inlive == 1 && !stop;
}
#endif

/* the network is waiting: handle the user meanwhile. 1 = stop the load */
int ui_poll()
{
	static Event e;
	long t;

	pg_spin();
	if (pg_phase == H_WAIT && pg_what[0]) {	/* WRP makes the page */
		t = now() - pg_tphase;
		if (t != pg_tshown) {
			pg_tshown = t;
			sprintf(pg_msg, "%.50s: waiting for %.60s, %ld s", pg_what,
				http_host, t);
			say(pg_msg);
		}
	}
#ifdef LIVE
	pg_livetick();
#endif
	if (!pg_headless)
		while (!stop && g_event(&e, 0))
			event(&e);
#ifdef DRAG
	/* the pointer moved in a drag: its place goes. Not if WRP answers
	 * the question that waits there soon anyway (mshort). */
	if (inlive == 1 && mq[0] && !mshort)
		stop = 1;
#endif
	return stop;
}

/* Rows of a picture that have come and are not on the screen yet: rows
 * ry0 up to ry1 - 1 of rim. A call that draws has a fixed cost (on a
 * 68030 Mac about 15 ms, and the status line 7 ms more): 44 calls for a
 * slice took longer than its pixels. So new rows wait, and go to the
 * screen ROWMS apart, with the progress. A display with no clock (the
 * 3B1, Idris) uses http.c's: on Idris that is a second apart. */
static Image *rim;
static int ry0, ry1;
static long rlast = -1;		/* the clock when rows were drawn last */
static int rdrawn;		/* rows went to the screen since it was set to 0 */
#define ROWMS 200

/* draw the rows that wait */
static void rowsdraw()
{
	Image *im = rim;
	Item *it;
	int i, a, f, y = ry0, n = ry1 - ry0;
	long p;

	rim = 0;
	if (!im || pg_headless)
		return;
	for (i = 0; i < nitems; ++i) {
		it = &items[i];
		if (it->type != I_IMAGE || it->img < 0 || &pg_imgs[it->img] != im ||
			i == pg_tall)
			continue;
		a = it->y - pg_top + y;
		pg_drawimage(i, a, a + n);
		rdrawn = 1;
		if (pg_popup >= 0 && a < pg_py + pg_ph && a + n > pg_py)
			pg_drawpop();
	}
	for (i = 0; pg_tall >= 0 && i < NSLICE; ++i) {
		if (im != &pg_slices[i].im)
			continue;
		p = items[pg_tall].y - pg_top + pg_slices[i].y0 - pg_oy + y;
		f = items[pg_tall].y - pg_top;	/* the frame's first row */
		/* only rows in the frame go to the screen (pg_drawtall), and
		 * count as drawn: the slice ahead below the frame is not
		 * drawn (the frame ends M rows above the window's end) */
		if (p < pg_viewh && p + n > 0 && p < f + items[pg_tall].h && p + n > f) {
			a = p < 0 ? 0 : (int)p;
			pg_drawtall(a, p + n < pg_viewh ? (int)(p + n) : pg_viewh);
			rdrawn = 1;
			if (pg_popup >= 0 && a < pg_py + pg_ph && p + n > pg_py)
				pg_drawpop();
		}
	}
	g_flush();
}

/* rows y up to y + n - 1 of im have come */
void img_rows(im, y, n)
Image *im;
int y, n;
{
	long t, res;

	http_pump();
	YIELD;			/* the Mac: the other programs run too */
	if (pg_headless) {
		pg_progress();
		return;
	}
	if (rim && rim != im)
		rowsdraw();
	if (!rim) {
		rim = im;
		ry0 = y;
		ry1 = y + n;
	} else {
		if (y < ry0)
			ry0 = y;
		if (y + n > ry1)
			ry1 = y + n;
	}
	t = g_ms();
	if (t < 0)
		t = nowms(&res);	/* a display with no clock: http.c's */
	if (rlast >= 0 && t >= rlast && t - rlast < ROWMS)
		return;
	rlast = t;
	pg_progress();
	rowsdraw();
}

static void imfree(im)
Image *im;
{
	if (im->bits)
		free((char *)im->bits);
	if (im->pal)
		free((char *)im->pal);
	if (rim == im)
		rim = 0;
#ifdef REMOTE
	if (!pg_headless && im >= &pg_slices[0].im && im <= &pg_slices[NSLICE - 1].im && im->w)
		g_drop((int)((Slice *)im - pg_slices));	/* im is its first member */
#endif
	im->bits = im->pal = 0;
	im->w = im->h = 0;
	im->kind = 0;
}

static void freeimgs()
{
	int i;

	for (i = 0; i < nimgs; ++i)
		imfree(&pg_imgs[i]);
	nimgs = 0;
}

static void freeslices()
{
	Slice *s;

	for (s = pg_slices; s < pg_slices + NSLICE; ++s) {
		imfree(&s->im);
		s->state = 0;
#ifdef LIVE
		s->ver = 0;
#endif
	}
}

/* why http_open() failed, for the status line. When it could not
 * connect: to WRP (from WRP's page), or to that server */
static char *openerr()
{
	char *c = http_err[0] ? ": " : "";

	if (stop)
		return "Stopped";
	if (!http_noconn)
		return http_err;
	if (wrpform() >= 0)
		sprintf(emsg, "Unable to connect to WRP at %.60s:%d%s%.60s. Ensure WRP is up and running.",
			http_host, http_port, c, http_err);
	else
		sprintf(emsg, "Unable to connect to %.60s:%d%s%.60s", http_host,
			http_port, c, http_err);
	return emsg;
}

/* no page, and WRP did not answer: the box in the middle of the window
 * says so, the status line, and the terminal */
/* the first n keys for the page have gone */
static void dropkeys(n)
int n;
{
	int i;

	for (i = n; i < kn; ++i)
		kbuf[i - n] = kbuf[i];
	kn -= n;
}

/* n bytes of s (Latin-1) as UTF-8 in d, max bytes with the 0: WRP reads
 * the keys as UTF-8 */
static void utf8(d, s, n, max)
char *d, *s;
int n, max;
{
	int c, i, j = 0;

	for (i = 0; i < n && j < max - 2; ++i) {
		c = s[i] & 0377;
		if (c < 0200)
			d[j++] = c;
		else {
			d[j++] = 0300 | c >> 6;
			d[j++] = 0200 | (c & 077);
		}
	}
	d[j] = 0;
}

/* WRP's K field in form f (hidden with kb) */
static Item *kfield(f)
int f;
{
	Item *it;
	int i;

	for (i = 0; i < nitems; ++i) {
		it = &items[i];
		if ((it->type == I_FIELD || it->type == I_HIDDEN) &&
			it->form == f && it->name && strieq(it->name, "k") && it->val)
			return it;
	}
	return (Item *)0;
}

/* n keys to WRP's /keys: WRP types them into the page, with no new
 * picture. Its answer: what has the keyboard now, the box's text, and
 * "page new" when the keys started a new page (its picture comes: St). */
static void keysreq(ks, n)
char *ks;
int n;
{
	static char kv[2 * KMAX + 1], ans[400];
	char *p, *e;
	int c, f, m, r, newp = 0, nf = -1;

	utf8(kv, ks, n, (int)sizeof kv);
	scopy(q, "/keys?k=", MAXURL);
	url_enc(q, kv);
	url_join(base, q, u);
	ui_what("");			/* nothing on the status line */
	stop = 0;
	loading = kbusy = 1;
	r = http_open(u, (char *)0);
	if (r >= 0) {
		for (m = 0; m < (int)sizeof ans - 1 && (c = http_getc()) >= 0;)
			ans[m++] = c;
		ans[m] = 0;
		r = http_status;
		http_close();
	}
	loading = kbusy = 0;
	if (stop) {			/* WRP may have typed them */
		if (!pending)
			say("Stopped");
		return;
	}
	if (r < 0) {
		say(openerr());
		return;
	}
	if (r != 200 || !strnieq(http_type, "text/plain", 10)) {
		say("WRP did not take the keys");
		return;
	}
	for (p = ans; *p; p = *e ? e + 1 : e) {
		for (e = p; *e && *e != LF; ++e)
			;
		m = e - p;
		if (m > 0 && p[m - 1] == '\r')
			--m;
		if (m >= 6 && strnieq(p, "focus ", 6)) {
			c = p[m];
			p[m] = 0;
			nf = pg_fkind(p + 6);
			p[m] = c;
		} else if (m >= 6 && strnieq(p, "value ", 6) && kn == 0) {
			p += 6;		/* the box's text: its end */
			m -= 6;
			if (m > (int)sizeof pg_kecho - 1) {
				p += m - ((int)sizeof pg_kecho - 1);
				m = (int)sizeof pg_kecho - 1;
			}
			for (c = 0; c < m; ++c)
				pg_kecho[c] = p[c];
			pg_kecho[m] = 0;
		} else if (m == 8 && strnieq(p, "page new", 8))
			newp = 1;
	}
	if (nf >= 0)
		pg_pfoc = nf;
#ifdef LIVE
	livenew = 0;			/* the user did something */
#endif
	f = wrpform();
	if (newp && f >= 0) {
		submit(f, stbutton(f));
		return;
	}
	showkeys();
}

/* Send the keys for the page that wait. Up to a Return: they go with
 * WRP's form, as its K, for the new picture (k=keys%0D, as K and Rt). If
 * a load waits, the keys before the Return go first, then that load. */
static void sendkeys()
{
	static char ks[KMAX + 1];
	Item *it;
	int f = wrpform(), i, n;

	if (!pg_direct || f < 0) {		/* not WRP's page now */
		kn = 0;
		return;
	}
	for (n = 0; n < kn && kbuf[n] != '\r'; ++n)
		;
	if (n < kn && !pending) {
		if ((it = kfield(f)) != 0)
			utf8(it->val, kbuf, n + 1, MAXVAL);
		dropkeys(n + 1);
		if (it) {
			submit(f, -1);
			it->val[0] = 0;
		}
		return;
	}
	for (i = 0; i < n; ++i)
		ks[i] = kbuf[i];
	dropkeys(n);
	if (n > 0)
		keysreq(ks, n);
}

static void nopage()
{
	scopy(pg_nbwhy, http_err[0] ? http_err : "can't connect",
		(int)sizeof pg_nbwhy);
	pg_nbox = stop ? NB_STOP : NB_FAIL;
	if (stop)
		sprintf(pg_msg, "Stopped. Return: connect to WRP");
	else
		sprintf(pg_msg, "Unable to connect to WRP at %.60s: %.80s. Return: try again",
			pg_nbat, pg_nbwhy);
	say(pg_msg);
	if (!stop) {
		fprintf(stderr, "archaic: unable to connect to WRP at %s: %s\n",
			pg_nbat, pg_nbwhy);
		fprintf(stderr, "archaic: ensure WRP is up and running. To use another address: archaic HOST:PORT\n");
		fflush(stderr);
	}
	pg_redraw(0, 0, pg_winw, pg_viewh);
}

/* the kind to ask for in black and white (k 0) or colors (1): 1 the small
 * one. In a trial, only pictures that are not drawn while they come (the
 * slices ahead) are of the kind on trial; the frame's slices are of the
 * kind in use, and do not wait for a slower one. With -t (no display)
 * all pictures count, and all are of the kind on trial. */
static int askkind(k)
int k;
{
	Choice *c = &chs[k];

	return c->trial && !pg_headless && !ahead ? !c->small : c->small;
}

/* http_accept: the picture types Archaic takes. One that it takes but
 * does not want now has q=0.5: WRP sends the smallest picture of the
 * types with the highest q. ABM and AB8 are fast to decode; ABM3 is
 * small. In colors the small kind is the smaller one of AB8 and the GIF.
 * AB8 needs a display with colors. */
static void setaccept()
{
	int col = idepth == 8;

	switch (fopt) {
	case F_GIF:
		http_accept = "text/html, image/gif";
		return;
	case F_ABM:
		http_accept = "text/html, image/x-abm, image/gif";
		return;
	case F_AB3:
		http_accept = "text/html, image/x-abm3, image/gif";
		return;
	case F_AB8:
		http_accept = col ? "text/html, image/x-abm, image/x-ab8, image/gif;q=0.5" :
			"text/html, image/x-abm, image/gif";
		return;
	case F_SMALL:
		http_accept = col ? "text/html, image/x-abm, image/x-abm3, image/x-ab8, image/gif" :
			"text/html, image/x-abm, image/x-abm3, image/gif";
		return;
	}
	sprintf(acc, "text/html, image/x-abm, image/x-abm3%s%s, image/gif%s",
		askkind(0) ? "" : ";q=0.5", col ? ", image/x-ab8" : "",
		col && !askkind(1) ? ";q=0.5" : "");
	http_accept = acc;
}

/* New colors in C: the pictures are not the ones that were timed. Both
 * kinds are timed again from the next pictures (a trial comes after 2):
 * there is no test again, it would take long on a slow line. */
static void newsums()
{
	Choice *c;
	int k;

	for (k = 0; k < 2; ++k) {
		c = &chs[k];
		if (c->trial)		/* back to the kind in use */
			c->small = !c->small;
		c->trial = 0;
		c->t[0] = c->t[1] = c->r[0] = c->r[1] = 0;
		c->n[0] = c->n[1] = 0;
	}
	setaccept();
}

/* A clock in ms for the pictures' times: the display's, or with none
 * http.c's. *res: how far off it can be. */
static long ptime(res)
long *res;
{
	long t = g_ms();

	if (t < 0)
		return nowms(res);
	*res = 20;			/* the Mac's clock ticks 60 times a second */
	return t;
}

/* The note that waits goes to WRP now, in a request of its own, with no
 * status line. Only a WRP that has the picture test takes it (wrptest);
 * with another one the note goes with the next request. */
static void sendnote()
{
	static char BIGTAB nu[MAXURL], w0[60];

	notenow = 0;
	if (!wrptest || !http_note)
		return;
	scopy(w0, pg_what, (int)sizeof w0);
	pg_what[0] = 0;
	url_join(wrpu, "archaic-test", nu);
	http_open(nu, (char *)0);
	http_close();
	scopy(pg_what, w0, (int)sizeof pg_what);
}

/* Kind i's time for 10 KB of the fast type, for the status line */
static void ktime(c, i, s)
Choice *c;
int i;
char *s;
{
	long t = c->t[i], r = c->r[i];

	while (t >= 0x20000L) {		/* t * 10240 fits in a long */
		t >>= 1;
		r >>= 1;
	}
	if (r < 1)
		r = 1;
	mstext(t * 10240 / r, s);
}

/* The picture im came whole, ms after the answer's header (the clock is
 * off by res at most): count it, and choose the kind to ask for next.
 * The time before the header (the connect, the request, WRP's work) is
 * the same for both kinds, and not counted: for small pictures it would
 * be most of the time, and hide what the kind does.
 *
 * Pictures of the two kinds are not the same pictures, so their times
 * are counted for a byte of the fast type: WRP says how long a small
 * picture is in the fast type (http_fast). At the start, and from time
 * to time, Archaic tries the other kind for NTRY pictures (more, up to
 * NTRYMAX, while a coarse clock can't tell). In a trial only the slices
 * ahead are of the kind on trial (askkind()). The other kind takes over
 * when its time is 10% less. If not, the next trial comes after twice as
 * many pictures (GAP0 up to GAPMAX), and after GAPCLEAR at least when
 * the other kind took 2 times as long. When the kind in use takes less
 * than 1/10 s a picture, there is nothing to win: no trial.
 *
 * WRP's log gets a note of each trial: its start, and how it ended, with
 * the two kinds' times for 10 KB of the fast type ("pictures in black
 * and white: now ABM3 (2.1 s for 10 KB, ABM 3.4 s); fast ..."); with -v
 * the sums go to stderr. The status line shows no trial: it shows each
 * slice that came, with its type, size and speed (sliceline()). */
static void choice(im, ms, res)
Image *im;
long ms, res;
{
	static char *kind[] = { "black and white", "colors" };
	static char ta[16], tb[16];
	Choice *c;
	long r = http_fast > 0 ? http_fast : http_len;
	int k, a, m, o, i, both, win;

	if (im->kind == P_ABM || im->kind == P_AB3)
		k = 0;
	else if ((im->kind == P_AB8 || im->kind == P_GIF) && im->depth == 8)
		k = 1;
	else
		return;
	if (fopt != F_AUTO || ms < 0 || r < 1024)
		return;
	c = &chs[k];
	a = askkind(k);			/* the kind this picture was asked as */
	m = c->small;			/* the kind in use, or on trial */
	o = !m;
	/* the fast type was the smallest: this picture is the same in both kinds */
	both = a && (im->kind == P_ABM || im->kind == P_AB8);
	for (i = 0; i < 2; ++i)
		if (i == a || both) {
			if (c->n[i] >= 16) {	/* older pictures count less */
				c->t[i] /= 2;
				c->r[i] /= 2;
				c->n[i] /= 2;
			}
			c->t[i] += ms;
			c->r[i] += r;
			++c->n[i];
		}
	if (c->n[m] < NTRY)
		return;
	if (c->n[o] < NTRY || (!c->trial && --c->left <= 0)) {
		if (!c->trial && c->t[m] < 100L * c->n[m]) {
			c->left = c->gap;	/* nothing to win: no trial */
			return;
		}
		if (c->n[o] >= NTRY) {		/* not the first trial: */
			c->t[o] = c->r[o] = 0;	/*  what is known is old */
			c->n[o] = 0;
		}
		c->small = o;			/* try the other kind */
		c->trial = 1;
		setaccept();
		sprintf(pnote, "pictures in %s: trial of %s starts (%s is in use)",
			kind[k], kindname[k][o], kindname[k][m]);
		http_note = pnote;
		return;
	}
	if (!c->trial)
		return;
	/* m is on trial, o is the kind in use */
	if (c->t[o] < 100L * c->n[o])
		win = 0;			/* nothing to win */
	else if (lesstime(c, m, o, 110, 1, res))
		win = 1;
	else if (c->n[m] < NTRYMAX && lesstime(c, m, o, 110, -1, res))
		return;				/* the clock can't tell yet */
	else
		win = lesstime(c, m, o, 110, 0, res);
	c->trial = 0;
	if (pg_verbose) {
		fprintf(stderr, "archaic: pictures in %s: fast %ld ms for %ld KB, small %ld ms for %ld KB\n",
			kind[k], c->t[0], (c->r[0] + 512) / 1024, c->t[1],
			(c->r[1] + 512) / 1024);
		fflush(stderr);
	}
	if (win)
		c->gap = GAP0;
	else {
		c->gap = c->gap >= GAPMAX / 2 ? GAPMAX :
			c->gap < GAP0 ? GAP0 : 2 * c->gap;
		if (c->gap < GAPCLEAR && lesstime(c, o, m, 200, 0, res))
			c->gap = GAPCLEAR;
		c->small = o;
		setaccept();
	}
	c->left = c->gap;
	i = c->small;			/* the kind from now on */
	ktime(c, i, ta);
	ktime(c, !i, tb);
	sprintf(pnote, "pictures in %s: %s %s (%s for 10 KB, %s %s); fast %ld ms for %ld KB, small %ld ms for %ld KB",
		kind[k], win ? "now" : "still", kindname[k][i], ta, kindname[k][!i],
		tb, c->t[0], (c->r[0] + 512) / 1024, c->t[1], (c->r[1] + 512) / 1024);
	http_note = pnote;
	notenow = 1;
}

/* A picture's load is over: its last rows go to the screen. If it came
 * whole (r: pic_load() said 0), its time since t0 (when its header was
 * here, and rdrawn was set to 0) is counted (choice). Not if rows of it
 * went to the screen meanwhile: drawing takes time that the slices which
 * come ahead do not have, and the first trial would have it in one kind
 * only. So of a page's slices, the ones that come ahead are counted. */
static void picdone(im, r, t0)
Image *im;
int r;
long t0;
{
	long res, t;

	if (rim)
		rowsdraw();
	http_sync();			/* http_got: all that the decoder took */
	if (r != 0 || stop || rdrawn || http_len <= 0 || http_got + 16 < http_len)
		return;
	t = ptime(&res);
	choice(im, t - t0, res);
}

/* a picture type's name for the status line: P_AB8 is "AB8" */
static char *ptname(kind)
int kind;
{
	static char *pn[] = { "", "GIF", "ABM", "ABM3", "AB8" };

	return pn[kind > 0 && kind < 5 ? kind : 0];
}

/* The type of the page's pictures, for its last status line: ", AB8"
 * (the slice in the frame, or the first picture), or "" with none */
static char *pagetype()
{
	static char t[12];
	int i, k = 0;

	for (i = 0; pg_tall >= 0 && !k && i < NSLICE; ++i)
		if (pg_slices[i].state == 2)
			k = pg_slices[i].im.kind;
	for (i = 0; !k && i < nimgs; ++i)
		k = pg_imgs[i].kind;
	t[0] = 0;
	if (ptname(k)[0])
		sprintf(t, ", %s", ptname(k));
	return t;
}

/* The status line of a slice that has come, into msg: part k of m, its
 * type, its size (len bytes), the time from the answer's header to its
 * last row (ms), and the bytes a second that makes:
 * "Picture part 3 of 9: ABM3, 5 KB in 2.7 s, 1.9 KB/s" */
static void sliceline(k, m, kind, len, ms)
long k, m, len, ms;
int kind;
{
	static char tt[16], sp[24];
	long v;

	mstext(ms, tt);
	sp[0] = 0;
	if (ms > 0 && len < 2000000L) {
		v = len * 1000 / ms;
		if (v >= 1048576L)
			sprintf(sp, ", %ld.%ld MB/s", v / 1048576L,
				v % 1048576L * 10 / 1048576L);
		else if (v >= 102400L)
			sprintf(sp, ", %ld KB/s", v / 1024);
		else if (v >= 1024)
			sprintf(sp, ", %ld.%ld KB/s", v / 1024, v % 1024 * 10 / 1024);
		else
			sprintf(sp, ", %ld bytes/s", v);
	}
	sprintf(pg_msg, "Picture part %ld of %ld: %s, %s in %s%s", k, m, ptname(kind),
		pg_bytes(len), tt, sp);
}

/* picture k of the n on the page: item i */
static void loadimg(i, k, n)
int i, k, n;
{
	Item *it = &items[i];
	Image *im = &pg_imgs[it->img];
	long t0, res;
	int r;

	url_join(base, it->text, u);
	if (n > 1)
		sprintf(pg_what, "Picture %d of %d", k, n);
	else
		scopy(pg_what, "Picture", (int)sizeof pg_what);
	if (http_open(u, (char *)0) < 0) {
		say(openerr());
		return;
	}
	t0 = ptime(&res);
	rdrawn = 0;
	if (http_status != 200) {
		sprintf(pg_msg, "Picture: HTTP %d", http_status);
		say(pg_msg);
		http_close();
		return;
	}
	im->depth = idepth;
	r = pic_load(im);
	picdone(im, r, t0);
	if (r == 0)
		pg_progress();
	else if (!stop) {
		sprintf(pg_msg, "Picture: can't show %s", http_type[0] ? http_type : "it");
		say(pg_msg);
	}
	lbytes += http_got;
	http_close();
	if (notenow)
		sendnote();
	if (im->w > 0 && (im->w != it->w || im->h != it->h)) {
		pg_layout();
		pg_redraw(0, 0, pg_winw, pg_winh);
	}
}

#ifdef REMOTE
/* The picture that comes goes on to the display, for its slot s (the
 * slice at page row y0): the display decodes it, shows its rows, and
 * counts its bytes in a bar of its own. The status line names it. */
static int rslice(s, y0, im)
int s;
long y0;
Image *im;
{
	int r;

	pg_rbar = http_len > 0;
	pg_progress();
	if (pg_rbar)
		g_gauge(pg_sright() - pg_pbarw(), pg_viewh + 3, pg_pbarw(), pg_fh - 2);
	r = g_slice(s, y0, im);
	pg_rbar = 0;
	return r;
}
#endif

/* the slice k of the tall picture: page rows *a up to *b; 0 if none */
static int srows(k, a, b)
long k, *a, *b;
{
	*a = sbase + k * ssize;
	*b = *a + ssize;
	if (*a < 0)
		*a = 0;
	if (*b > items[pg_tall].ih)
		*b = items[pg_tall].ih;
	return *b > *a;
}

/* the slice that has page row r */
static long sk(r)
long r;
{
	return r < sbase ? -1L : (r - sbase) / ssize;
}

/* is slot i the slice k? */
static int sis(i, k)
int i;
long k;
{
	long a, b;

	return pg_slices[i].state == 2 && srows(k, &a, &b) &&
		pg_slices[i].y0 == a && pg_slices[i].y0 + pg_slices[i].im.h == b;
}

/* 1 if a slice that the frame shows is not here */
static int sneed()
{
	long a, b, k, k1;
	int j;

	if (pg_tall < 0 || ssize <= 0)
		return 0;
	k1 = sk(pg_oy + items[pg_tall].h - 1);
	for (k = sk(pg_oy); k <= k1; ++k) {
		if (!srows(k, &a, &b))
			continue;
		for (j = 0; j < NSLICE && !sis(j, k); ++j)
			;
		if (j == NSLICE)
			return 1;
	}
	return 0;
}

/* how far slot i is from the frame (0: it shows in it) */
static long sdist(i)
int i;
{
	Slice *s = &pg_slices[i];
	long e = pg_oy + items[pg_tall].h;

	if (s->y0 >= e)
		return s->y0 - e + 1;
	if (s->y0 + s->im.h <= pg_oy)
		return pg_oy - s->y0 - s->im.h + 1;
	return 0;
}

/* get page rows a up to b of the tall picture into slot i */
static void getslice(i, a, b)
int i;
long a, b;
{
	Slice *s = &pg_slices[i];
	int n, c, r, ok = 0, was = pg_spinon, info = pg_pinfo;
	long k, m, t0, res, ms = 0, blen = 0;
#ifdef LIVE
	long ver = 0, wb = 0;
#endif

	if (!quiet)
		pg_spinto(1);
	imfree(&s->im);
	s->im.depth = idepth;
	s->y0 = a;
	s->state = 1;
#ifdef LIVE
	s->ver = 0;
#endif
	k = sk(a) - sk(0L) + 1;
	m = sk(items[pg_tall].ih - 1) - sk(0L) + 1;
	sprintf(pg_what, quiet ? "Picture part %ld of %ld (ahead)" :
		"Picture part %ld of %ld", k, m);
	url_join(base, items[pg_tall].text, surl);
	for (n = 0; surl[n] && surl[n] != '?'; ++n)
		;
	c = surl[n] ? '&' : '?';
	n = pg_len(surl);
	scopy(ssave, pg_sline, (int)sizeof ssave);
	loading = 1;
	ahead = quiet;		/* a slice ahead: the kind on trial (askkind) */
	setaccept();
	if (n > MAXURL - 30)
		say("Picture: the address is too long");
	else {
		sprintf(surl + n, "%cy=%ld&h=%ld", c, a, b - a);
		if (http_open(surl, (char *)0) < 0) {
#ifdef LIVE
			wb = http_wire();
#endif
			say(openerr());
		} else {
			t0 = ptime(&res);
			rdrawn = 0;
			r = -1;
#ifdef LIVE
			ver = http_ver;		/* before the next http_open() */
#endif
			if (http_status == 200) {
#ifdef REMOTE
				if (!pg_headless)
					r = rslice(i, a, &s->im);
				else
#endif
				r = pic_load(&s->im);
				picdone(&s->im, r, t0);
				ms = ptime(&res) - t0;
				blen = http_len;
			}
			if (http_status != 200) {
				sprintf(pg_msg, "Picture: HTTP %d", http_status);
				say(pg_msg);
			} else if (r == -2) {		/* REMOTE: see g_slice */
				sprintf(pg_msg, "Picture: this display takes only ABM, not %.40s. Use a newer WRP",
					http_type);
				say(pg_msg);
			} else if (r == -3)
				say("Picture: the terminal has no memory for it. Make the window smaller");
			else if (r < 0) {
				if (!stop)
					say("Picture: can't show the slice");
			} else if (s->im.h != b - a)	/* the server ignored y and h */
				say("Picture: WRP did not send the rows asked for");
			else {
				ok = 1;
				lbytes += http_got;
				pg_progress();	/* all of it */
			}
			http_close();
#ifdef LIVE
			wb = http_wire();	/* before the next http_open() */
#endif
			if (notenow)
				sendnote();
		}
	}
#ifdef LIVE
	if (lvagain > 0 && !quiet) {	/* a live update asked for it again */
		--lvagain;
		http_madd(wb);
	}
#endif
	loading = ahead = 0;
	setaccept();
	pg_spinto(was);
	if (ok && !stop) {
		s->state = 2;
#ifdef LIVE
		s->ver = ver;
#endif
		if (info) {		/* this slice's type, size and speed */
			sliceline(k, m, s->im.kind, blen, ms);
			say(pg_msg);
			pg_pinfo = 1;
		} else
			say(ssave);
		return;
	}
	imfree(&s->im);
	s->state = 0;
	if (!pending)		/* Esc, or an error: wait for a scroll */
		sstop = 1;
	if (stop && !pending)
		say("Stopped");
}

/* get one slice: one the frame shows that is missing, else (nb, the
 * ones nearby) the next one below or above. 1 if it got one, or tried.
 * (Not "near": Microsoft's C for NT still has it as a word of its own.) */
static int slicework(nb)
int nb;
{
	static long want[NSLICE];
	long a, b, k0, k1;
	int i, j, k, m, n, v, best;

	if (pg_tall < 0 || ssize <= 0 || sstop)
		return 0;
	k0 = sk(pg_oy);
	k1 = sk(pg_oy + items[pg_tall].h - 1);
	want[0] = k0;
	for (n = 1; k0 + n <= k1 && n < NSLICE - 2; ++n)
		want[n] = k0 + n;
	v = n;			/* want[0] up to want[v - 1] are in the frame */
	if (nb) {		/* a frame's height ahead: 1 slice, if they are as high */
		m = (int)((items[pg_tall].h + ssize - 1) / ssize);
		for (j = 1; j <= m && n < NSLICE - 1; ++j)
			want[n++] = sdir > 0 ? k1 + j : k0 - j;
		want[n++] = sdir > 0 ? k0 - 1 : k1 + 1;
	}
	for (i = 0; i < n; ++i) {
		if (!srows(want[i], &a, &b))
			continue;
		for (j = 0; j < NSLICE && !sis(j, want[i]); ++j)
			;
		if (j < NSLICE)
			continue;	/* here */
		/* a slot: an empty one, else the farthest one not wanted */
		best = -1;
		for (j = 0; j < NSLICE; ++j) {
			if (!pg_slices[j].state) {
				best = j;
				break;
			}
			for (k = 0; k < n && !sis(j, want[k]); ++k)
				;
			if (k == n && (best < 0 || sdist(j) > sdist(best)))
				best = j;
		}
		if (best < 0)
			return 0;
		quiet = i >= v;
		getslice(best, a, b);
		quiet = 0;
		return 1;
	}
	return 0;
}

/* the address in WRP's form (the page WRP shows), or "" */
static char *wrpurl()
{
	Item *it;
	int i;

	for (i = 0; i < nitems; ++i) {
		it = &items[i];
		if (pg_isurl(it) && it->val)
			return it->val;
	}
	return pg_empty;
}

/* WRP's ISMAP picture on a page with WRP's form. It is the tall picture
 * if it is higher than its frame: load() sees after the layout. */
static void findtall()
{
	Item *it;
	int f, i;

	pg_tall = -1;
	f = wrpform();
	if (f < 0)
		return;
	for (i = 0; i < nitems; ++i) {
		it = &items[i];
		if (it->type == I_IMAGE && it->ismap && it->href && it->iw > 0 &&
			it->ih > 0) {
			pg_tall = i;
			return;
		}
	}
}

/* the width of WRP's picture on this page, or 0 */
static int picw()
{
	Item *it;
	int i;

	for (i = 0; i < nitems; ++i) {
		it = &items[i];
		if (it->type == I_IMAGE && it->ismap && it->href)
			return it->iw > 0 ? it->iw :
				it->img >= 0 ? pg_imgs[it->img].w : 0;
	}
	return 0;
}

/* The window's width changed: once it has stayed the same for 0.4 s
 * (with no clock: at once), and WRP's picture is not as wide as the
 * window, send WRP's form with St and the new width. 1 if it did. */
static int rewide()
{
	long t = g_ms();
	int f, w, h, pw;

	if (t >= 0 && t >= rest && t - rest < 400)
		return 0;
	resz = 0;
	f = wrpform();
	pw = picw();
	if (f < 0 || pw <= 0)
		return 0;
	pg_picsize(&w, &h);
	if (w >= pw - 1 && w <= pw + 1)
		return 0;	/* as wide (WRP's zoom may round it) */
	submit(f, stbutton(f));
	pwide = 1;
	return 1;
}

/* Keys went to the page, and then none for pg_rsec seconds (-r): WRP's
 * picture again (St), so that it shows the typed text and what the page
 * did with it (a list of suggestions). Not in a password box, and not
 * where the display has no clock (the 3B1, Idris: the slow ones). load()
 * sets pg_rsec to 0 when such a picture took longer than pg_rsec. Meanwhile
 * the wait bar's blocks go out, a block a second. 1 if it asked for it. */
static int refresh()
{
	long t = g_ms();
	int f = wrpform(), n;

	if (f < 0 || !pg_refreshon(t)) {
		pg_rdue = 0;
		if (pg_kwait >= 0) {	/* no new picture: no wait bar */
			pg_kwait = -1;
			pg_drawstatus();
			g_flush();
		}
		return 0;
	}
	if (kn > 0 || kbusy || pending)
		return 0;
	n = pg_waitleft(t);
	if (pg_kwait >= 0 && n != pg_kwait) {	/* a block goes out */
		pg_kwait = n;
		pg_drawwait(0);
		g_flush();
	}
	if (n > 0)
		return 0;
	pg_rdue = 0;
	submit(f, stbutton(f));
	prefr = 1;
	return 1;
}

#ifdef LIVE
/* Live updates: WRP sends the parts of the tall picture that changed.
 *
 * WRP keeps the page of the tall picture in its browser. A slice comes
 * with the version of the picture that its rows are of (X-Wrp-Ver; an
 * older WRP sends none, and then Archaic asks nothing). When Archaic has
 * nothing else to do, it asks WRP what changed in the slices that the
 * frame shows, since the oldest of their versions:
 *
 *	GET picture?y=Y&h=H&since=V&d=D
 *
 * (D: the slices' pixels are 1 bit or 8.)
 * WRP answers when something changes (a clock, a typed letter, a menu),
 * or after about a minute with "nothing"; then Archaic asks again. The
 * answer (WRP's live.go has all of it): "ABU1", a letter, the new
 * version (4 bytes), and for 'u' rectangles: their place on the page and
 * their rows, packed as ABM's (1 bit) or AB8's (colors, the slice's).
 * Archaic puts them into the slices and on the screen: only they are
 * drawn. 's': too much changed, the slices come again. 'p': the page is
 * another one, or its height is: WRP's picture comes again (St), LNEW
 * times at most until the user does something, so that a page that
 * changes again and again makes no loop. 'n': nothing.
 *
 * The question waits in http.c as any load does, and ui_poll() handles
 * the user meanwhile. A key for the page, a click, or a scroll to other
 * slices ends it (stop): that goes first, then Archaic asks again. A
 * scroll in the same slices does not: the answer is drawn where its rows
 * then are. Nothing shows on the status line. Esc while nothing else
 * loads: no more of them for this page. -l 0: none at all.
 *
 * A slow computer or line: WRP sees how long Archaic needs from one
 * answer to its next question, and sends that much less often. An
 * update is never more bytes than the slices are: then WRP says 's'.
 * One that took longer than LSLOW: no more for this page.
 * Only with LIVE (archaic.h): not for the DMD 5620, whose slices are in
 * the terminal. */
#define LNEW 3

/* no more live updates for this page */
static void livequit(why)
char *why;
{
	pg_loff = 1;
	if (pg_verbose)
		fprintf(stderr, "archaic: live: off for this page: %s\n", why);
	pg_liveshow();
}

/* A rectangle of an update, w x h pixels at x, page row y, its rows in
 * lbuf: into the slices that have its rows, and on the screen where the
 * frame shows them */
static void liverect(x, y, w, h)
int x, w, h;
long y;
{
	Item *it = &items[pg_tall];
	Slice *s;
	register unsigned char *p, *q;
	register int j;
	int i, bpl, col, dw, sy, fy = it->y - pg_top;
	long r, r0, r1, lo, hi;

	for (i = 0; i < NSLICE; ++i) {
		s = &pg_slices[i];
		if (s->state != 2 || !s->im.bits)
			continue;
		bpl = s->im.depth == 8 ? w : (w + 7) / 8;
		col = s->im.depth == 8 ? x : x / 8;
		r0 = y > s->y0 ? y : s->y0;
		r1 = y + h < s->y0 + s->im.h ? y + h : s->y0 + s->im.h;
		if (r0 >= r1 || col + bpl > s->im.bpl)
			continue;
		for (r = r0; r < r1; ++r) {
			p = s->im.bits + (r - s->y0) * s->im.bpl + col;
			q = lbuf + (r - y) * bpl;
			j = bpl;
			do
				*p++ = *q++;
			while (--j);
		}
		/* the rows of them that the frame shows */
		lo = pg_oy + (fy < 0 ? -fy : 0);
		hi = pg_oy + (fy + it->h > pg_viewh ? pg_viewh - fy : it->h);
		if (r0 < lo)
			r0 = lo;
		if (r1 > hi)
			r1 = hi;
		dw = it->x + x + w > pg_vieww ? pg_vieww - it->x - x : w;
		if (r0 >= r1 || dw <= 0)
			continue;
		sy = fy + (int)(r0 - pg_oy);
		/* from the rectangle's own rows, which are bpl bytes each:
		 * a display may read a whole row of the bpl it gets, and
		 * the slice's rows are longer than the rectangle's */
		p = lbuf + (r0 - y) * bpl;
		if (s->im.depth != 8)
			g_bits(it->x + x, sy, dw, (int)(r1 - r0), p, bpl);
		else if (s->im.pal)
			g_pix(it->x + x, sy, dw, (int)(r1 - r0), p, bpl,
				s->im.pal);
		if (pg_popup >= 0 && sy < pg_py + pg_ph && sy + (int)(r1 - r0) > pg_py &&
			it->x + x < pg_px + pg_pw && it->x + x + dw > pg_px)
			pg_drawpop();	/* the open list is above the page */
	}
}

/* Ask WRP what changed in the slices that the frame shows, and show it:
 * see above. 0: no live updates now (the main loop then waits for the
 * user); 1: it asked. */
static int livework()
{
	static char BIGTAB lu[MAXURL];
	static Event e;
	Slice *s;
	long a = 0, b = 0, a1, b1, k, k0, k1, since = 0, ver = -1, y, n, g0;
	long t0, res, ms, bytes = 0;
	int i, j, c, f, x, w, h, kind, bpl, wh = -1, nr = 0, got = 0, bad = 0;
	int dep = 0;
	char *why = "a bad answer";

	if (!pg_lopt || pg_loff || pg_headless || pg_tall < 0 || ssize <= 0 || sstop)
		return 0;
	/* what the user did meanwhile goes first: the main loop again */
#ifdef DRAG
	/* not the pointer's moves in a drag: they wait for this question's
	 * answer */
	for (i = 0; !stop && g_event(&e, 0);) {
		if (e.type != E_MOVE || mst != 2 || pg_bpart)
			++i;
		event(&e);
	}
#else
	for (i = 0; !stop && g_event(&e, 0); ++i)
		event(&e);
#endif
	if (i || stop || quit || pending || kn > 0 || pg_bpart || resz)
		return 1;
#ifdef DRAG
	if (mq[0] && (mqnow || !mturn))
		return 1;		/* the mouse for the page goes first */
#endif
	k0 = sk(pg_oy);
	k1 = sk(pg_oy + items[pg_tall].h - 1);
	for (k = k0; k <= k1; ++k) {
		if (!srows(k, &a1, &b1))
			continue;
		for (j = 0; j < NSLICE && !sis(j, k); ++j)
			;
		if (j == NSLICE)
			return 0;
		s = &pg_slices[j];
		if (s->ver <= 0 || !s->im.bits || (s->im.depth == 8 && !s->im.pal))
			return 0;		/* this WRP has none */
		if (!got++) {
			a = a1;
			since = s->ver;
			dep = s->im.depth;
		}
		if (s->im.depth != dep)
			return 0;
		b = b1;
		if (s->ver < since)
			since = s->ver;
	}
	if (!got)
		return 0;
	lvagain = 0;		/* the frame's slices are here: none is due */
	if (!lbuf && !(lbuf = (unsigned char *)malloc((unsigned)LBUF))) {
		livequit("no memory");
		return 0;
	}
	url_join(base, items[pg_tall].text, lu);
	for (i = 0; lu[i] && lu[i] != '?'; ++i)
		;
	c = lu[i] ? '&' : '?';
	i = pg_len(lu);
	if (i > MAXURL - 60) {
		livequit("the picture's address is too long");
		return 0;
	}
	sprintf(lu + i, "%cy=%ld&h=%ld&since=%ld&d=%d", c, a, b - a, since, dep);
#ifdef DRAG
	/* what did the mouse events change? WRP does not wait long. (The
	 * 60 above has room for it: the rest is 50 characters at most.) */
	mshort = mturn;
	mturn = 0;
	if (mshort)
		sprintf(lu + pg_len(lu), "&w=%d", MWAIT);
#endif
	ui_what("");			/* nothing on the status line */
	lk0 = k0;
	lk1 = k1;
	inlive = 1;
	if (http_open(lu, (char *)0) < 0) {
		inlive = 0;
		http_madd(http_wire());
		if (!stop)		/* WRP is gone: the next click says so */
			livequit(http_err);
		return 1;
	}
	inlive = 2;			/* the answer comes */
	t0 = ptime(&res);
	if (http_status != 200 || !strnieq(http_type, "application/x-wrp-live", 22))
		bad = 1;
	else if (http_num(4) != LMAGIC || (wh = http_getc()) < 0 ||
		(ver = http_num(4)) < 0 || (nr = (int)http_num(2)) < 0)
		bad = !stop;
	else if (wh == 'u') {
		for (i = 0; i < nr; ++i) {
			x = (int)http_num(2);
			y = http_num(4);
			w = (int)http_num(2);
			h = (int)http_num(2);
			kind = http_getc();
			n = http_num(3);
			if (n < 0)		/* the answer was cut: all of */
				break;		/*  it comes again */
			bpl = kind == '8' ? w : (w + 7) / 8;
			if (x < 0 || w <= 0 || h <= 0 || y < a || y + h > b ||
				x + w > items[pg_tall].iw ||
				(kind == '1' ? dep == 8 || (x & 7) :
				kind != '8' || dep != 8) ||
				(long)bpl * h > LBUF) {
				bad = 1;
				why = "a rectangle that does not fit";
				break;
			}
			http_sync();
			g0 = http_got;
			if (pic_rect(lbuf, w, h, kind == '8' ? 8 : 1) < 0) {
				bad = !stop;
				break;
			}
			http_sync();
			if (http_got - g0 != n) {
				bad = 1;
				break;
			}
			liverect(x, y, w, h);
			bytes += n;
		}
		if (i == nr)			/* all of it is here */
			for (j = 0; j < NSLICE; ++j)
				if (pg_slices[j].state == 2 && pg_slices[j].y0 >= a &&
					pg_slices[j].y0 < b)
					pg_slices[j].ver = ver;
		g_flush();
	}
	http_close();
	inlive = 0;
	http_madd(http_wire());		/* for the status line: see http_rate */
	ms = ptime(&res) - t0;
	if (pg_verbose && wh > 0)
		fprintf(stderr, "archaic: live: rows %ld to %ld since %ld: %c, version %ld, %d of %d rectangles, %ld bytes, %ld ms%s\n",
			a, b, since, wh, ver, wh == 'u' ? i : 0, nr, bytes, ms,
			stop ? " (stopped)" : "");
	if (bad) {
		livequit(why);
		return 1;
	}
	if (stop)			/* the user did something: that first */
		return 1;
	switch (wh) {
	case 'u':
		if (ms > LSLOW) {
			pg_loff = 1;
			say("Live updates are off for this page: the last one took too long");
			pg_liveshow();
		}
		break;
	case 'n':
		break;
	case 's':			/* the frame's slices again */
		for (j = 0; j < NSLICE; ++j)
			if (pg_slices[j].state == 2 && pg_slices[j].y0 >= a &&
				pg_slices[j].y0 < b) {
				pg_slices[j].state = pg_slices[j].ver = 0;
				++lvagain;	/* its bytes: the live updates' */
			}
		break;
	case 'p':			/* WRP's picture again */
		f = wrpform();
		if (f < 0 || livenew >= LNEW) {
			pg_loff = 1;
			if (f >= 0)
				say("Live updates are off for this page: it changes again and again");
			pg_liveshow();
			break;
		}
		++livenew;
		submit(f, stbutton(f));
		plive = 1;
		break;
	default:			/* 'x': WRP has none for this picture */
		livequit("WRP has none for this picture");
	}
	return 1;
}
#endif

/* Has the page (n bytes at p) a form? */
static int hasform(p, n)
char *p;
int n;
{
	int i;

	for (i = 0; i + 5 <= n; ++i)
		if (p[i] == '<' && strnieq(p + i, "<form", 5))
			return 1;
	return 0;
}

/* the first line of the page that has text, less its tags: the status
 * line for an error from WRP */
static void errline(p, n)
char *p;
int n;
{
	int i, c, k, tag = 0;

	scopy(pg_msg, "WRP: ", (int)sizeof pg_msg);
	k = pg_len(pg_msg);
	for (i = 0; i < n && k < 130; ++i) {
		c = p[i] & 0377;
		if (c == '<')
			tag = 1;
		else if (tag) {
			if (c == '>')
				tag = 0;
		} else if (c == LF || c == '\r') {
			if (k > 5)
				break;
		} else if (c == ' ' || c == '\t') {
			if (k > 5 && pg_msg[k - 1] != ' ')
				pg_msg[k++] = ' ';
		} else if (c > ' ' && c < 0177)
			pg_msg[k++] = c;
	}
	while (k > 5 && pg_msg[k - 1] == ' ')
		--k;
	pg_msg[k] = 0;
	if (k == 5)
		scopy(pg_msg + 5, "an answer with no page", (int)sizeof pg_msg - 5);
}

/* the window's title: the page's title. WRP's page is titled WRP and
 * the page's address: there the window says the address. With no page
 * (or no title): Archaic. The version is on the status line. */
static char *wintitle()
{
	char *s = title;

	if (wrpform() >= 0 && strnieq(title, "WRP", 3) &&
		(title[3] == 0 || title[3] == ' '))
		s = title[3] ? title + 4 : "";
	return *s ? s : "Archaic";
}

/* The file that keeps WRP's address (WRPFILE in archaic.h), or 0 if there
 * is no place for it */
static char *wrpfile()
{
	static char fn[300];
#ifdef WRPHOME
	char *h = getenv(WRPHOME);

	if (!h || !*h || pg_len(h) > 270)
		return 0;
	sprintf(fn, "%s%s%s", h, h[pg_len(h) - 1] == '/' ? "" : "/", WRPFILE);
#else
#ifdef WRPPROG
	int n;

#ifdef _WIN32
	if (!nt_self(fn, 270))
		fn[0] = 0;
#else
	scopy(fn, prog, 270);
#endif
	for (n = pg_len(fn); n > 0 && fn[n - 1] != '/' && fn[n - 1] != '\\' &&
		fn[n - 1] != ':'; --n)
		;
	scopy(fn + n, WRPFILE, 20);
#else
	scopy(fn, WRPFILE, (int)sizeof fn);
#endif
#endif
	return fn;
}

/* the address in that file, or 0 */
static char *keptwrp()
{
	FILE *f;
	char *fn = wrpfile();
	int c, n = 0;

	if (!fn || (f = fopen(fn, "r")) == 0)
		return 0;
	while (n < MAXVAL - 1 && (c = getc(f)) != EOF && c > ' ')
		q[n++] = c;
	q[n] = 0;
	fclose(f);
	return n > 0 ? q : 0;
}

/* WRP answered at the address that the user typed: into the file with it,
 * for the next start */
static void keepwrp()
{
	FILE *f;
	char *fn = wrpfile();
	int n = pg_len(wrpu), bad;

	newwrp = 0;
	if (!fn)
		return;
	f = fopen(fn, "w");
	if (f) {
		bad = (int)fwrite(wrpu, 1, n, f) != n || putc('\n', f) == EOF;
		if (fclose(f) == EOF)
			bad = 1;
	}
	if (!f || bad)
		fprintf(stderr, "archaic: can't write WRP's address to %s\n", fn);
}

static void load(url, post)
char *url, *post;
{
	Item *it;
	static char fname[40];
	static char fval[MAXVAL];
	int i, n, c, k, nk, fromwrp = wrpform() >= 0, byclick = pclick;
	int byresize = pwide, byrefr = prefr;
	char *done = note;	/* the last status line, if not the usual one */
	static char ksave[sizeof pg_kecho];
	long oldh, tr = g_ms(), t;
#ifdef LIVE
	int bylive = plive;	/* a live update asked for this picture */

	plive = 0;
#endif
	pclick = pwide = prefr = 0;
	pg_rdue = 0;		/* the new picture has the keys typed so far */
	note = 0;
	scopy(lurl, url, MAXURL);
	scopy(pg_nbat, url, 60);	/* until ui_note() has its host and port */
	if (post)
		scopy(lbody, post, MAXURL);
	loading = 1;
	oldpic = fromwrp;
	pg_spinto(1);
	stop = 0;
	t0 = now();
	lbytes = 0;
	scopy(pg_what, "Page", (int)sizeof pg_what);
	if (http_open(lurl, post ? lbody : (char *)0) < 0) {
		if (stop && pending)	/* the next load is waiting */
			goto out;
		if (nitems == 0)	/* no page: nothing to click */
			nopage();
		else
			say(openerr());
		goto out;
	}
	if (strnieq(http_type, "image/", 6) && fromwrp) {
		sprintf(pg_msg, "Not shown: a picture (%.60s)", http_type);
		say(pg_msg);		/* WRP's page stays */
		http_close();
		goto out;
	} else if (strnieq(http_type, "image/", 6)) {
		/* a picture alone: a page with just that picture */
		http_close();
		sprintf(page, "<TITLE>%.150s</TITLE><IMG SRC=\"", http_url);
		scopy(page + pg_len(page), http_url, 1501);	/* no %.1500s: */
		scopy(page + pg_len(page), "\">", 3);	/*  see I_IMAGE in click() */
		n = pg_len(page);
	} else if (http_type[0] && !strnieq(http_type, "text/", 5)) {
		sprintf(pg_msg, "Not shown: %.60s (HTTP %d)", http_type, http_status);
		say(pg_msg);
		http_close();
		goto out;
	} else {
		n = 0;
		while ((c = http_getc()) >= 0) {
			if (n < MAXPAGE)
				page[n++] = c;
			if ((http_got & 255) == 0)
				pg_progress();
		}
		pg_progress();
		lbytes += http_got;
		http_close();
#ifdef LIVE
		if (bylive)		/* for the status line: see http_rate */
			http_madd(http_wire());
#endif
		if (stop) {
			if (!pending)
				say(http_err[0] ? http_err : "Stopped");
			goto out;
		}
		page[n] = 0;
		/* WRP's error: its page stays. After a click on an old
		 * picture, WRP's new picture comes (St). */
		if (fromwrp && !hasform(page, n)) {
			errline(page, n);
			say(pg_msg);
			if (byclick && wrpform() >= 0) {
				submit(wrpform(), stbutton(wrpform()));
				note = "The picture was old: here is WRP's new one. Click again.";
			}
			goto out;
		}
	}
	/* the new page */
	fname[0] = fval[0] = 0;
	if (pg_focus >= 0 && items[pg_focus].name) {
		scopy(fname, items[pg_focus].name, (int)sizeof fname);
		if (items[pg_focus].val)
			scopy(fval, items[pg_focus].val, MAXVAL);
	}
	oldh = pg_tall >= 0 ? items[pg_tall].ih : 0L;
	scopy(base, http_url, MAXURL);
	pg_focus = pg_popup = pg_pressed = -1;
	pg_top = 0;
	pg_tall = -1;
	freeimgs();
	freeslices();
#ifdef LIVE
	pg_loff = 0;		/* live updates: this page has them again */
	if (!bylive)
		livenew = 0;	/* the user asked for it */
	lvagain = bylive ? 2 : 0;	/* the frame's slices: their bytes too */
#endif
	pg_nbox = 0;
	if (html_parse(page, n) < 0)
		say("The page is too big: only its start is shown");
	oldpic = 0;
	for (i = 0; i < nitems; ++i)
		if (items[i].type == I_IMAGE && nimgs < MAXIMG)
			items[i].img = nimgs++;
	scopy(ksave, pg_kecho, (int)sizeof ksave);
	pg_wrpforms();
	if (newwrp && wrpform() >= 0)	/* WRP is where the user said */
		keepwrp();
	if (byrefr)		/* the same box: its text stays on the status line */
		scopy(pg_kecho, ksave, (int)sizeof pg_kecho);
	if (!pg_headless)
		g_title(wintitle());
	findtall();
	pg_layout();
#ifdef REMOTE
	/* the display keeps the picture, and gets it as slices: also a
	 * picture that fits */
	if (pg_headless)
#endif
	if (pg_tall >= 0 && items[pg_tall].ih <= items[pg_tall].h
#ifdef LIVE
		/* (not with a WRP that tells what changes on the page: that
		 * goes by slices, so a picture that fits is one slice. See
		 * livework) */
		&& (pg_headless || pg_lbtn < 0)
#endif
		) {
		pg_tall = -1;	/* it fits: an ordinary picture */
		pg_layout();
	}
	if (pg_tall < 0 || !spage[0] || !strieq(spage, wrpurl()))
		pg_oy = 0;		/* a new page: its top. The same page: stay */
	else if (byresize && oldh > 0)	/* in proportion: it is wider */
		pg_oy = lscale(pg_oy, items[pg_tall].ih, oldh);
	/* for the next page. Not at its load: the user types in the address
	 * box, and a page with just that address would look like this one,
	 * and start at this one's place */
	scopy(spage, wrpurl(), MAXURL);
	ssize = 0;
	sstop = 0;
	tallfix();
	/* the field that had the keyboard keeps it. Not with keys straight
	 * to the page (direct): after Go, the keys go to the new page */
	for (i = 0; fname[0] && (!pg_direct || byresize) && i < nitems; ++i) {
		it = &items[i];
		if (it->type == I_FIELD && it->name && strieq(it->name, fname)) {
			pg_focus = i;
			if (byresize && it->val)	/* keep what was typed */
				scopy(it->val, fval, MAXVAL);
			break;
		}
	}
	pg_redraw(0, 0, pg_winw, pg_winh);
	for (i = nk = 0; i < nitems; ++i)
		if (items[i].type == I_IMAGE && items[i].img >= 0 && i != pg_tall)
			++nk;
	for (i = k = 0; i < nitems && !stop; ++i)
		if (items[i].type == I_IMAGE && items[i].img >= 0 && i != pg_tall)
			loadimg(i, ++k, nk);
	while (!stop && slicework(0))	/* the frame of the tall picture */
		;
#ifdef LIVE
	lvagain = 0;
#endif
	if (stop) {
		if (!pending)
			say("Stopped");
		goto out;
	}
#ifdef LIVE
	if (byrefr && pg_direct && !pg_livecan())
#else
	if (byrefr && pg_direct)
#endif
		showkeys();
	else if (done)
		say(done);
	else {
		sprintf(pg_msg, "%ld s, %s%s  %.150s", now() - t0, pg_bytes(lbytes),
			pagetype(), base);
		say(pg_msg);
		pg_pinfo = 1;
	}
	/* too slow to come while the user types: no more of them */
	if (byrefr && tr >= 0 && (t = g_ms()) >= tr && t - tr > pg_rsec * 1000L) {
		sprintf(pg_msg, "The picture took %ld s: no new pictures while you type",
			(t - tr + 500) / 1000);
		say(pg_msg);
		pg_rsec = 0;
	}
out:
	if (nitems == 0 && pg_nbox && pg_nbox < NB_FAIL && !pending) {
		/* an answer, but no page: the box asks for the address */
		pg_nbox = stop ? NB_STOP : NB_FAIL;
		scopy(pg_nbwhy, "the answer is not a page of WRP",
			(int)sizeof pg_nbwhy);
		pg_redraw(0, 0, pg_winw, pg_viewh);
	}
	loading = 0;
	oldpic = 0;
	pg_spinto(0);
	if (pg_pressed >= 0) {
		i = pg_pressed;
		pg_pressed = -1;
		pg_drawone(i);
	}
}


/* -t: what the page is made of */
static void dump()
{
	static char *tn[] = { "?", "text", "br", "para", "field", "button",
		"hidden", "select", "image" };
	static char *kn[] = { "none", "gif", "abm", "abm3", "ab8", "?" };
	Item *it;
	Image *im;
	Slice *s;
	Opt *o;
	int i, j;

	printf("page %s\n", base);
	printf("title \"%s\", %d items, %d forms; status: %s\n", title, nitems,
		nforms, pg_sline);
	for (i = 0; i < nforms; ++i)
		printf("form %d: %s \"%s\"\n", i, forms[i].post ? "POST" : "GET",
			forms[i].action);
	for (i = 0; i < nitems; ++i) {
		it = &items[i];
		printf("%3d %-6s %3d %3d %3d %3d", i, tn[it->type], it->x, it->y,
			it->w, it->h);
		if (it->form >= 0)
			printf(" f%d", it->form);
		if (it->name)
			printf(" %s", it->name);
		if (it->val)
			printf(" =\"%s\"", it->val);
		if (it->type == I_TEXT || it->type == I_BUTTON || it->type == I_IMAGE)
			printf(" \"%s\"", it->text);
		if (pg_icon(it) || pg_lpict(it))
			printf(" icon");
		if (it->type == I_SELECT) {
			printf(" sel %d:", it->sel);
			for (j = 0; j < it->nopt; ++j) {
				o = &opts[it->opt + j];
				printf(" %s%s=%s", o->dis ? "-" : "", o->val, o->text);
			}
		}
		if (it->href)
			printf(" href=%s", it->href);
		if (it->ismap)
			printf(" ismap");
		if (i == pg_tall) {	/* the slice at the top of the frame */
			for (j = 0; j < NSLICE; ++j) {
				s = &pg_slices[j];
				if (s->state == 2 && s->y0 <= pg_oy && pg_oy < s->y0 + s->im.h)
					printf(" got %dx%d %s sum %08lx%s", s->im.w, s->im.h,
						kn[s->im.kind < 5 ? s->im.kind : 5], pic_sum(&s->im),
						s->im.depth == 8 ? " colors" : "");
			}
			printf(" tall %dx%ld at %ld", it->iw, it->ih, pg_oy);
		} else if (it->type == I_IMAGE && it->img >= 0) {
			im = &pg_imgs[it->img];
			printf(" got %dx%d %s sum %08lx%s", im->w, im->h,
				kn[im->kind < 5 ? im->kind : 5], pic_sum(im),
				im->depth == 8 ? " colors" : "");
		}
		printf("\n");
	}
	fflush(stdout);
}

static void writepbm()
{
	Image *im = 0;
	int i;

	for (i = 0; i < nimgs && !im; ++i)
		if (pg_imgs[i].bits)
			im = &pg_imgs[i];
	for (i = 0; i < NSLICE && !im; ++i)	/* the tall picture's first slice */
		if (pg_slices[i].state == 2 && pg_slices[i].y0 <= pg_oy &&
			pg_oy < pg_slices[i].y0 + pg_slices[i].im.h)
			im = &pg_slices[i].im;
	if (!im) {
		fprintf(stderr, "archaic: no picture for %s\n", pbm);
		return;
	}
	if (pic_save(im, pbm) < 0)
		fprintf(stderr, "archaic: can't write %s\n", pbm);
}

/* the display's colors, in words */
static char *cname(n)
long n;
{
	if (n <= 2)
		return "black and white";
	if (n >= 1L << 24)
		return "millions of colors";
	if (n > 256)
		return "thousands of colors";
	sprintf(pg_nb, "%ld colors", n);
	return pg_nb;
}

/* The update (update.c), once a run: WRP's first page is here, and there
 * is nothing else to do. The question is quiet; the status line says
 * only what the user needs: a newer Archaic is out, or installed, or an
 * install failed (the terminal too). A click stops it: it tries again
 * later, up to 3 times. Esc stops it for this run. */
static void autoupd()
{
	int r, info = pg_pinfo;

	scopy(ssave, pg_sline, (int)sizeof ssave);
	loading = 1;
	r = upd_run(wrpu, prog);
	loading = 0;
	if (r == U_STOP && pending && --updon > 0)
		return;
	updon = 0;
	if (r == U_OUT || r == U_DONE || r == U_FAIL) {
		say(upd_msg);
		fprintf(stderr, "archaic: %s\n", upd_msg);
		fflush(stderr);
	} else if (r == U_STOP && !pending)
		say("Stopped");
	else if (!pending) {
		say(ssave);	/* the status line as it was */
		pg_pinfo = info;
	}
}

/* The picture test. Once a run, when WRP's page is here and Archaic has
 * nothing to do, it gets a test picture from WRP (a part of a sample
 * page, as wide as the frame and a quarter as high: on a slow line the
 * test takes long), in the colors in use, first in the kind that is fast
 * to decode, then in the small kind, and times the two. The status line
 * shows each one as it comes ("Picture test 1 of 2 (ABM): 3 of 7 KB"),
 * then the result: "Picture test: ABM3 is used (2.2 s, ABM 3.5 s)". The
 * small kind is used if it took 10% less. WRP's log gets the start and
 * the result. Later the pictures of the pages are timed, and the choice
 * can change (choice()): when the two took 2 times as long, one as the
 * other, the next trial comes after GAPCLEAR pictures; when they were
 * near (30%), with the next pictures (the small test picture shows less
 * of what the small kind gains on a page).
 * No second picture when the first one took less than 1/10 s (nothing to
 * win), or when its answer's header says the fast type: the same picture
 * (in colors AB8 is often smaller than the GIF).
 * A WRP with no test: Archaic starts with the fast kind, and choice()
 * does it all. A click or a key stops the test, and a scroll when the
 * frame needs a slice: it comes again later (3 times at most), with the
 * first picture's time if that came whole. Esc stops it for this run.
 * Not with -f. */
static void pictest()
{
	static Image tim;
	static char BIGTAB tu[MAXURL], cs[12], ta[16], tb[16];
	static char *tname[2][2] = { { "ABM", "ABM3" }, { "AB8", "GIF" } };
	static char BIGTAB ku[MAXURL];		/* a test whose first picture came: */
	static long kt, kn;		/*  its address, time and bytes */
	Choice *c;
	long t0, res = 20, fast = 0;
	long t[2], n[2];
	int k, m, r = -1, w, h, win, was, alike = 0, one, notest = 0, info = pg_pinfo;

	k = pg_ncol > 2;
	if (k && idepth != 8) {		/* colors on a black and white display: GIFs */
		ptest = 0;
		return;
	}
	c = &chs[k];
	was = c->small;
	pg_picsize(&w, &h);
	h = h / 4 > 64 ? h / 4 : 64;	/* a quarter: see above */
	h = (int)maxrows(w, (long)h);
	if (pg_cval[0])
		sprintf(cs, "%.7s", pg_cval);
	else if (pg_wrpcol)
		sprintf(cs, "WRP's");	/* no c: WRP's own colors */
	else
		sprintf(cs, "%d", pg_ncol);
	if (!pg_cval[0] && pg_wrpcol)
		sprintf(pg_msg, "archaic-test?w=%d&h=%d", w, h);
	else
		sprintf(pg_msg, "archaic-test?w=%d&h=%d&c=%s", w, h, cs);
	url_join(wrpu, pg_msg, tu);
	scopy(ssave, pg_sline, (int)sizeof ssave);
	loading = intest = ahead = 1;
	tstop = 0;
	t[0] = t[1] = n[0] = n[1] = 0;
	m = 0;
	if (kn > 0 && pg_same(ku, tu)) {	/* the first picture came before */
		t[0] = kt;
		n[0] = kn;
		m = 1;
	}
	kn = 0;
	sprintf(pnote, "picture test starts: %s, then %s (%dx%d, %s)",
		tname[k][0], tname[k][1], w, h, cs);
	http_note = pnote;
	for (; m < 2; ++m) {
		c->small = m;
		setaccept();
		sprintf(pg_what, "Picture test %d of 2", m + 1);
		r = -1;
		if (http_open(tu, (char *)0) < 0)
			;
		else if (http_status != 200 || !strnieq(http_type, "image/", 6))
			notest = 1;		/* an older WRP */
		else if (m && strieq(http_type, k ? "image/x-ab8" : "image/x-abm")) {
			alike = 1;		/* the fast type: the same picture */
			t[1] = t[0];
			n[1] = n[0];
			r = 0;
		} else {
			t0 = ptime(&res);
			tim.depth = idepth;
#ifdef REMOTE
			r = rslice(NSLICE, 0L, &tim);	/* the display's test slot */
#else
			r = pic_load(&tim);
#endif
			http_sync();
			if (r != 0 || stop || http_len <= 0 || http_got + 16 < http_len)
				r = -1;
			t[m] = ptime(&res) - t0;
			n[m] = http_len;
			if (http_fast > 0)
				fast = http_fast;
			if (m)			/* the fast type was the smaller one */
				alike = tim.kind == P_ABM || tim.kind == P_AB8;
			pg_progress();
			imfree(&tim);
#ifdef REMOTE
			g_drop(NSLICE);
#endif
		}
		http_close();
		if (r != 0 || (m == 0 && t[0] < 100))
			break;
	}
	one = r == 0 && m == 0;		/* the first picture alone */
	loading = intest = ahead = 0;
	pg_what[0] = 0;
	if (r != 0) {			/* no test, or it was stopped */
		if (m == 1 && !notest) {	/* the first picture came whole */
			scopy(ku, tu, MAXURL);
			kt = t[0];
			kn = n[0];
		}
		c->small = was;
		setaccept();
		if (notest || !stop || !(pending || tstop))
			ptest = 0;
		else
			--ptest;
		if (!pending) {
			say(stop && !notest && !tstop ? "Stopped" : ssave);
			if (!stop || notest || tstop)
				pg_pinfo = info;	/* the line as it was */
		}
		tstop = 0;
		return;
	}
	ptest = 0;
	wrptest = 1;
	c->t[0] = t[0];
	c->r[0] = n[0];
	c->n[0] = NTRY;
	c->t[1] = one ? 0 : t[1];
	c->r[1] = one ? 0 : fast > 0 ? fast : n[0];
	c->n[1] = one ? 0 : NTRY;	/* none: no trial while pictures are fast */
	win = !one && !alike && t[0] >= 100 && lesstime(c, 1, 0, 110, 1, res);
	c->small = win;
	c->trial = 0;
	c->left = c->gap = GAP0;
	if (!one && !alike) {
		if (lesstime(c, win, !win, 200, 0, res))
			c->left = c->gap = GAPCLEAR;
		else if (!lesstime(c, win, !win, 130, 0, res))
			c->left = 1;
	}
	setaccept();
	mstext(t[win], ta);
	mstext(t[!win], tb);
	if (one)
		sprintf(pg_msg, "Picture test: %s is used, %s (fast enough)",
			tname[k][0], ta);
	else if (alike)
		sprintf(pg_msg, "Picture test: %s is used, %s (%s is not smaller)",
			tname[k][0], ta, k ? "the GIF" : "ABM3");
	else
		sprintf(pg_msg, "Picture test: %s is used (%s, %s %s)", tname[k][win],
			ta, tname[k][!win], tb);
	say(pg_msg);
	pg_pinfo = 1;
	sprintf(pnote, "p%.200s", pg_msg + 1);
	http_note = pnote;
	sendnote();
}

/* one step of the -s script */
static void runscript()
{
	static Event e;
	long t;
	int c;

	c = *script++ & 0377;
	e.type = E_KEY;
	e.key = c;
	if (c == '@') {
		e.type = E_DOWN;
		e.x = e.y = 0;
		e.key = 1;
		while (*script >= '0' && *script <= '9')
			e.x = e.x * 10 + *script++ - '0';
		if (*script == ',')
			++script;
		while (*script >= '0' && *script <= '9')
			e.y = e.y * 10 + *script++ - '0';
		if (*script == ';')
			++script;
	} else if (c == '~')
		e.key = '\r';
	else if (c == '%') {
		for (t = now() + 2; now() < t;)
			ui_poll();
		return;
	}
	event(&e);
	if (e.type == E_DOWN) {
		e.type = E_UP;
		event(&e);
	}
}

/* --help: all the options, short. Lines of at most 79 characters. */
static char rhelp[50];		/* -r's default, as showhelp() prints it */
static char *helpl[] = {
	"  =WxH+X+Y     window size and place (also -g WxH+X+Y)",
	"  -a           also show WRP's M, T and C menus",
	"  -c n         pictures in n colors, 2 to 256 (default: the display's or WRP's)",
	"  -f type      ask WRP for one type of pictures: gif, abm, abm3, ab8 or small",
	"               (default: Archaic times them, and asks for the faster kind)",
	"  -t           test: no window, print the page and its pictures",
	"  -v           status messages also to stderr",
	"  -o file      at the end, save the first picture (PBM or PPM)",
	"  -s script    play a script, then quit (~ Return, @x,y; click, % wait 2 s)",
	"  -r n         keys typed into the page: a new picture after n s with no",
	rhelp,
#ifdef LIVE
	"  -l n         live updates of the page's picture: 1 (default) or 0, none",
#endif
	"  -u           update Archaic now, then quit",
	"  -n           no updates",
	"  --version    print the version, then quit",
	"  --help       print this help, then quit",
	0
};

static void showhelp()
{
	int i;

	sprintf(rhelp, "               keys (default %d, 0 never)", RDEF);
	printf("Archaic v%s: a web browser for old systems, through WRP\n",
		VERSION);
	printf("usage: archaic [options] [url]\n");
	printf("  url          WRP's address (default: $WRP, else the last one typed in the\n");
	printf("               window, else %s)\n", DEFURL);
	for (i = 0; helpl[i]; ++i)
		printf("%s\n", helpl[i]);
}

int main(argc, argv)
int argc;
char **argv;
{
	static Event e;
	static char *fname[] = { "gif", "abm", "abm3", "ab8", "small" };
	char *a, *url = 0, *geom = 0;
	int i, upd = 0;

	prog = argv[0];
	for (i = 1; i < argc; ++i) {
		a = argv[i];
		if (a[0] == '=')
			geom = a;
		else if (a[0] == '-' && a[1] && !a[2] &&
			(a[1] == 'a' || a[1] == 't' || a[1] == 'v' || a[1] == 'u' ||
			a[1] == 'n')) {
			if (a[1] == 'a')
				pg_allset = 1;
			else if (a[1] == 't')
				pg_headless = 1;
			else if (a[1] == 'u')
				upd = 1;
			else if (a[1] == 'n')
				updon = 0;
			else
				pg_verbose = 1;
		} else if (a[0] == '-' && a[1] && !a[2] && i + 1 < argc &&
			(a[1] == 'o' || a[1] == 's' || a[1] == 'g' || a[1] == 'c' ||
#ifdef LIVE
			a[1] == 'l' ||
#endif
			a[1] == 'f' || a[1] == 'r')) {
			if (a[1] == 'f') {
				a = argv[++i];
				for (fopt = F_GIF; fopt <= F_SMALL &&
					!strieq(a, fname[fopt - 1]); ++fopt)
					;
				if (fopt > F_SMALL) {
					fprintf(stderr, "archaic: -f takes gif, abm, abm3, ab8 or small\n");
					return 2;
				}
			} else if (a[1] == 'r') {
				a = argv[++i];
				pg_rsec = pg_atoin(a);
				if (*a < '0' || *a > '9' || pg_rsec > 3600) {
					fprintf(stderr, "archaic: -r takes 0 to 3600 seconds\n");
					return 2;
				}
#ifdef LIVE
			} else if (a[1] == 'l') {
				a = argv[++i];
				pg_lopt = pg_atoin(a) != 0;
				if (*a < '0' || *a > '1' || a[1]) {
					fprintf(stderr, "archaic: -l takes 0 or 1\n");
					return 2;
				}
#endif
			} else if (a[1] == 'o')
				pbm = argv[++i];
			else if (a[1] == 's')
				script = argv[++i];
			else if (a[1] == 'c') {
				copt = pg_atoin(argv[++i]);
				if (copt < 2 || copt > 256) {
					fprintf(stderr, "archaic: -c takes 2 to 256 colors\n");
					return 2;
				}
			} else
				geom = argv[++i];
		} else if (pg_same(a, "--version")) {
#ifdef SYSID
			printf("Archaic v%s for %s\n", VERSION, SYSNAME);
#else
			printf("Archaic v%s\n", VERSION);
#endif
			return 0;
		} else if (pg_same(a, "--help")) {
			showhelp();
			return 0;
		} else if (a[0] == '-') {
#ifdef LIVE
			fprintf(stderr, "usage: archaic [=WxH+X+Y] [-a] [-c colors] [-f type] [-t] [-v] [-o file] [-s script] [-r secs] [-l n] [-u] [-n] [--version] [--help] [url]\n");
#else
			fprintf(stderr, "usage: archaic [=WxH+X+Y] [-a] [-c colors] [-f type] [-t] [-v] [-o file] [-s script] [-r secs] [-u] [-n] [--version] [--help] [url]\n");
#endif
			return 2;
		} else
			url = a;
	}
	if (!url)
		url = getenv("WRP");
	if (!url || !url[0])
		url = keptwrp();
	if (!url)
		url = DEFURL;
	setwrp(url);
	if (upd) {		/* -u: the update alone, with no window */
		pg_headless = 1;
		i = upd_run(wrpu, prog);
		fprintf(i == U_NONE || i == U_DONE ? stdout : stderr,
			"archaic: %s\n", upd_msg);
		return i == U_NONE || i == U_DONE ? 0 : 1;
	}
	if (pg_headless) {
		updon = 0;	/* -t: no updates */
		pg_winw = 640;
		pg_winh = 400;
		pg_fh = 13;
		pg_fb = 10;
	} else {
		if (g_open(geom, &pg_winw, &pg_winh) < 0) {
			fprintf(stderr, "archaic: can't open the display\n");
			return 1;
		}
		g_font(&pg_fh, &pg_fb);
		g_title(wintitle());	/* Archaic: no page yet */
	}
	pg_cw = pg_tw("0", 1);
	pg_bar = !pg_headless && g_bar;
	pg_vieww = pg_bar ? pg_winw - SBW : pg_winw;
	pg_viewh = pg_winh - pg_fh - 3;
	/* the colors: what the display shows (-t: none, or -c's) */
	dcolors = pg_headless ? (copt ? (long)copt : 2L) : g_colors();
	if (dcolors < 2)
		dcolors = 2;
	/* a colormap of 256 (8 bits): 216, the web colors (WRP makes GIP's
	 * pictures for them), as the old browsers had. They are the same on
	 * every page, and x11.c takes cells only for the ones a picture
	 * uses. C has 256 too. Millions: WRP's own colors, as its -g says
	 * (216n by default, the fastest): Archaic sends no c, and C stays at
	 * WRP's line (setcol). */
	pg_wrpcol = !copt && dcolors > 256;
	pg_ncol = copt ? copt : dcolors >= 256 ? 216 : (int)dcolors;
	pg_cmenu = dcolors > 2;
	idepth = pg_cmenu ? 8 : 1;
	setaccept();
	sprintf(pg_msg, "Archaic %s, %s", VERSION, cname(dcolors));
	say(pg_msg);
	gowrp();
	while (!quit) {
		/* keys for the page first: they came before the load */
		if (kn > 0 && !(pending && kbuf[0] == '\r')) {
			sendkeys();
			continue;
		}
		if (pending) {
			pending = 0;
			load(pendurl, pendpost ? pendbody : (char *)0);
			if (pg_headless)
				dump();
			continue;
		}
		stop = 0;
		if (script) {
			if (!*script)
				break;
			if (!pg_headless)
				while (g_event(&e, 0))
					event(&e);
			/* the slices a scroll needs come before the next step */
			if (!pg_headless && slicework(1))
				continue;
			runscript();
			continue;
		}
		if (pg_headless)
			break;
		if (resz) {		/* a new width: WRP's picture again */
			if (!rewide() && resz && g_event(&e, 2))
				event(&e);
			continue;
		}
#ifdef DRAG
		/* The mouse for the page (mousereq). A press and a release
		 * go at once. The pointer's place goes when Archaic has asked
		 * what the place before it changed: so the picture follows a
		 * pointer that keeps moving. */
		if (mq[0] && (mqnow || !mturn)) {
			mousereq();
			continue;
		}
#endif
#ifdef REMOTE
		/* on that slow line a slice takes 10 s and more: none while a
		 * part of the scroll bar is held. It comes when the button is
		 * let go, for the place where the page then is */
		if (!pg_bpart)
#endif
		if (slicework(1))	/* the frame's slices, then the next ones */
			continue;
		if (ptest > 0 && fopt == F_AUTO && nitems > 0 && wrpform() >= 0) {
			pictest();	/* once a run, on WRP's page */
			continue;
		}
		if (updon > 0 && nitems > 0 && wrpform() >= 0) {
			autoupd();	/* once a run, on WRP's page */
			continue;
		}
		if (pg_rdue && refresh())	/* the typed keys in a new picture */
			continue;
#ifdef LIVE
		/* what changed on the page: the question waits at WRP until
		 * something does. Not while a part of the scroll bar is held */
		if (!pg_bpart && livework())
			continue;
		pg_livetick();
#endif
#ifdef DRAG
		if (mq[0]) {		/* no live updates now: the mouse goes */
			mturn = 0;
			continue;
		}
#endif
		/* a part of the scroll bar held down, a new picture due, or
		 * the status line shows what the live updates took of the
		 * line a moment ago (it goes down to 0): wait 1/10 s at most */
		if (g_event(&e, (pg_bpart && pg_bpart != B_DRAG) || pg_rdue
#ifdef LIVE
			|| pg_livebusy()
#endif
			? 2 : 1))
			event(&e);
		else if (pg_bpart)
			bartick();
	}
	if (pbm)
		writepbm();
	if (!pg_headless)
		g_close();
	return 0;
}
