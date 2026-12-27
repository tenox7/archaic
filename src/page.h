/* page.h - what page.c and main.c share: the page on the screen. page.c
 * has the variables (pg_) and draws them; main.c changes them. */
#ifndef PAGE_H
#define PAGE_H

#define M 4		/* margin */
#define PAD 2		/* inside fields, buttons and menus */

extern int pg_winw, pg_winh;	/* the window */
extern int pg_vieww, pg_viewh;	/* its page part: less the scroll bar, the status line */
extern int pg_fh, pg_fb, pg_cw;	/* font height, baseline, width of "0" */
extern int pg_top;		/* how far the page is scrolled */
extern int pg_headless, pg_verbose, pg_allset;	/* -t, -v, -a */
extern Image pg_imgs[MAXIMG];
extern int pg_wrpf[MAXFORM];	/* the form is WRP's */

/* The tall picture: WRP's picture of a whole page (sl=1), higher than
 * the window. Its item is a frame under WRP's form, tallh high, that
 * shows the page from row pg_oy down; only the frame scrolls. The picture
 * comes in slices as high as the frame (lower ones with SLICEMAX): page
 * rows sbase + k * ssize up to the next slice. Archaic keeps NSLICE of
 * them: the ones in the frame, and the next ones below and above, which
 * it gets while the user reads (slicework). */
#ifndef NSLICE
#define NSLICE 4
#endif
typedef struct slice {
	Image im;
	long y0;		/* the page row of its first row */
	int state;		/* 0 empty, 1 loading, 2 here */
#ifdef LIVE
	long ver;		/* the version of WRP's picture that its rows
				 * are of (live updates), 0 if WRP names none */
#endif
} Slice;
extern Slice BIGTAB pg_slices[NSLICE];
extern int pg_tall;		/* its item, or -1 */
extern long pg_oy;		/* the page row at the top of the frame */
extern int pg_rbar;		/* REMOTE: the display draws the progress bar */

/* Archaic's own scroll bar, for systems that have none (g_bar), in the
 * style of the Atari ST's GEM: at the right of the page part, an arrow
 * box at each end, between them a dotted shaft with a white elevator.
 * The elevator's length shows how much of the page is in the window,
 * its place where. An arrow scrolls a quarter of the window, a click in
 * the shaft a window; held down, they repeat. The elevator is dragged. */
#define SBW 17			/* the bar's width: a line and 16 pixels */
#define SBH 16			/* an arrow box's height, less its line */
#define B_UP 1			/* the parts of the bar */
#define B_DN 2
#define B_PGUP 3
#define B_PGDN 4
#define B_DRAG 5
extern int pg_bar;		/* Archaic draws the scroll bar */
extern int pg_bpart;		/* the part held down, or 0 */

extern int pg_focus;		/* field with the keyboard */
extern int pg_popup;		/* menu with its list open */
extern int pg_pressed;		/* button shown pressed */
extern int pg_px, pg_py, pg_pw, pg_ph, pg_prow;	/* the open list */
#define XW 11			/* the clear button of WRP's url field */

extern char pg_sline[200];	/* the status line */
extern long pg_plen;		/* its progress bar: of plen bytes, 0 none */
extern int pg_spinon;		/* the spinner turns: a load the user asked for runs */
extern char pg_what[60];		/* what is coming: "Page", "Picture 1 of 2" ... */
extern int pg_phase;		/* what http_open() does with it (H_), 0 none */
extern long pg_tphase, pg_tshown;	/* when the phase began; the second shown */
extern int pg_pinfo;		/* the status line is a page's last line, a
				 * slice's line or the test's result: the
				 * next slice's line takes its place */
extern int pg_kwait;		/* the wait bar's blocks (pg_drawwait), -1 none */
extern char pg_nb[24];		/* a number as text */
extern char pg_msg[200];		/* a status line to be */

/* the box in the middle of an empty window: Archaic has no page yet, and
 * says what it does with WRP, or why it has no page. It has a field with
 * WRP's address, which has the keyboard: the user can type another one
 * (main.c: boxkey) */
#define NB_CONNECT 1		/* connecting to WRP */
#define NB_WAIT 2		/* WRP makes the page */
#define NB_FAIL 3		/* no page: pg_nbwhy says why */
#define NB_STOP 4		/* no page: the user stopped it */
extern int pg_nbox;
extern char pg_nbat[80];		/* WRP's address, host:port */
extern char pg_nbwhy[100];
extern Item pg_nbit;		/* its field */

/* WRP's form: the colors, and the keys that go straight to the page */
extern int pg_ncol;		/* the colors asked of WRP, 2 to 256 */
extern int pg_wrpcol;		/* millions of colors, no -c: WRP's own (its -g) */
extern int pg_cmenu;		/* the display has colors: WRP's C menu is shown */
extern char pg_cval[8];		/* the line chosen in C, as 128n, or "" */
#define F_NONE 0		/* what has the keyboard on the page: nothing */
#define F_TEXT 1		/* a box for text */
#define F_PASS 2		/* a password */
#define F_ANY 3			/* after Tab: WRP says which (as stars meanwhile) */
extern int pg_direct;		/* this WRP takes keys as they are typed */
extern int pg_pfoc;		/* what has the keyboard on the page: F_ */
extern char pg_kecho[61];	/* the end of the box's text, for the status line */
#define RDEF 3			/* -r: its default */
extern int pg_rsec;		/* -r: the picture again after rsec s with no keys */
extern long pg_klast;		/* g_ms() when the last key went to the page */
extern int pg_rdue;		/* keys went to the page since its last picture */
#ifdef LIVE
extern int pg_lopt;		/* -l: live updates, 0 none */
extern int pg_loff;		/* none for this page: WRP has none, an answer
				 * was bad, Esc, or the page changes again and
				 * again */
extern int pg_lbtn;		/* the button for them, in WRP's form (its lv:
				 * this WRP has them), or -1 */
#endif
#ifdef DRAG
extern int pg_mcan;		/* this WRP takes mouse events (its lv is 2) */
#endif
extern char pg_empty[];		/* "" */

/* page.c's functions */
int pg_len P((char *s));
int pg_atoin P((char *s));
int pg_tw P((char *s, int n));
int pg_sright P((void));
int pg_pbarw P((void));
void pg_spin P((void));
#ifdef LIVE
int pg_livecan P((void));
#endif
int pg_refreshon P((long t));
int pg_waitleft P((long t));
void pg_drawwait P((int all));
void pg_drawstatus P((void));
void pg_spinto P((int on));
void pg_showstatus P((void));
int pg_same P((char *a, char *b));
char *pg_bytes P((long n));
void pg_progress P((void));
int pg_isurl P((Item *it));
char **pg_icon P((Item *it));
char **pg_lpict P((Item *it));
void pg_drawtall P((int r0, int r1));
void pg_drawimage P((int i, int r0, int r1));
void pg_drawpop P((void));
int pg_maxtop P((void));
long pg_curpos P((void));
long pg_maxpos P((void));
int pg_barpos P((int *a, int *b, int *ey, int *eh));
void pg_drawbar P((void));
void pg_showbar P((void));
void pg_boxfield P((void));
void pg_redraw P((int rx, int ry, int rw, int rh));
void pg_drawone P((int i));
#ifdef LIVE
void pg_livetick P((void));
int pg_livebusy P((void));
void pg_liveshow P((void));
#endif
void pg_openpop P((int i));
void pg_closepop P((void));
void pg_layout P((void));
int pg_ours P((Item *it));
int pg_iscmenu P((Item *it));
int pg_isdmenu P((Item *it));
int pg_fkind P((char *s));
void pg_wrpforms P((void));
void pg_picsize P((int *w, int *h));

#endif
