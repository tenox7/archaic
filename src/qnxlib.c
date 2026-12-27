/* qnxlib.c - a small C library for Archaic on QNX 2 (C86 Plus, large
 * model). C86 Plus's own (cliblfd.lib) was sold with the compiler and is
 * not on the disk. This has what Archaic and QNX Windows' library
 * (qwl.lib) call, no more. qnx0.asm has the start and the kernel calls.
 *
 * QNX 2 is a kernel that sends messages. The task administrator is task
 * 1, the file system task 2, the devices (the consoles) task 3. The
 * messages are in the C compiler's /lib/task_msgs.h and /lib/io.h.
 */
#include <stdio.h>
#include <stdlib.h>
#include "qnxlib.h"

/* ---- messages ---- */

unsigned receivem(unsigned tid, unsigned n, Mx *m);
unsigned creceivem(unsigned tid, unsigned n, Mx *m);
int ker_vc_destroy(unsigned vid, unsigned how);

unsigned send(tid, s, r, ns, nr)
unsigned tid, ns, nr;
char *s, *r;
{
	Mx a, b;

	MX(a, s, ns);
	MX(b, r, nr);
	return sendm(tid, 1, 1, &a, &b);
}

unsigned receive(tid, m, n)
unsigned tid, n;
char *m;
{
	Mx a;

	MX(a, m, n);
	return receivem(tid, 1, &a);
}

unsigned creceive(tid, m, n)
unsigned tid, n;
char *m;
{
	Mx a;

	MX(a, m, n);
	return creceivem(tid, 1, &a);
}

int vc_release(vid)
unsigned vid;
{
	return ker_vc_destroy(vid, 1);
}

/* the task that has the name (at most 7 characters), on node nid (0: this
 * node and the net): its number, or a virtual circuit to it; 0: none */
unsigned name_locate(name, nid, size)
char *name;
unsigned nid, size;
{
	static char m[16];
	unsigned t;

	if (strlen(name) > 8)
		return 0;
	if (nid != My_nid && nid != 0)
		return 0;		/* other nodes: Archaic needs none */
	memset(m, 0, sizeof m);
	m[0] = 18;			/* TA_DREGISTER, which also asks */
	strcpy(m + 7, name);
	if (send(1, m, m, sizeof m, sizeof m) != 1 || m[0])
		return 0;
	t = *(unsigned *)(m + 3);
	nid = *(unsigned *)(m + 1);
	if (nid == My_nid || nid == 0)
		return t;
	return vc_create(nid, t, size);
}

/* attach to a free port from lo to hi (0, 0: any): its number; 0: none is
 * free */
int attach_port(lo, hi)
unsigned lo, hi;
{
	if (!lo) {
		lo = 32;
		hi = 59;
	}
	for (; lo <= hi; ++lo)
		if (!attach(lo))		/* who had it before */
			return lo;
	return 0;
}

/* C86's signal(): Archaic lets the kernel end it */
long signal(sig, f)
int sig;
long f;
{
	return 0;
}

int delay(ticks)
unsigned ticks;
{
	static unsigned timer;
	static char m[27];

	if (!timer)
		timer = detach(1);	/* who has port 1: the timer */
	if (!timer)
		return -1;
	memset(m, 0, sizeof m);
	m[1] = 1;			/* from now. m[0] 0: answer then */
	*(unsigned *)(m + 2) = ticks;
	return send(timer, m, m, sizeof m, sizeof m) == timer ? 0 : -1;
}

long time(p)
long *p;
{
	static char m[6];
	long t;

	memset(m, 0, sizeof m);
	m[0] = 28;			/* TA_TIME: seconds since 1980 */
	send(1, m, m, sizeof m, sizeof m);
	t = *(long *)(m + 2);
	if (p)
		*p = t;
	return t;
}

/* the environment is in a task of its own, on port 10 */
char *getenv(name)
char *name;
{
	static char m[258];
	unsigned t = detach(10);

	if (!t || strlen(name) > 255)
		return 0;
	m[0] = 0x66;
	strcpy(m + 1, name);
	if (send(t, m, m, strlen(name) + 2, sizeof m) != t || m[0])
		return 0;
	return m + 1;
}

/* ---- memory ---- */

/* A block of BIG bytes and more is a segment of its own (up to 64 KB);
 * its address is then seg:0. The small ones come from segments of ARENA
 * bytes: each has a header of 4 bytes, its size and 1 if it is in use. */
#define BIG 4096
#define ARENA 16384
#define NARENA 24
static char *arena[NARENA];
static int narena;

static char *newseg(n)
unsigned n;
{
	static char m[6];
	unsigned long a;

	m[0] = 7;			/* TA_ALLOC_SEG */
	*(unsigned *)(m + 1) = (n >> 4) + ((n & 15) != 0);
	m[3] = 0;
	*(unsigned *)(m + 4) = 0;
	send(1, m, m, sizeof m, sizeof m);
	if (m[0])
		return 0;
	a = (unsigned long)*(unsigned *)(m + 1) << 16;
	return (char *)a;
}

static void freeseg(p)
char *p;
{
	static char m[3];

	m[0] = 12;			/* TA_FREE_SEG */
	*(unsigned *)(m + 1) = (unsigned)((unsigned long)p >> 16);
	send(1, m, m, sizeof m, sizeof m);
}

#define SIZE(p) (*(unsigned *)(p))
#define USED(p) (*(unsigned *)((p) + 2))

char *malloc(n)
unsigned n;
{
	char *a, *p, *q, *e;
	int i;

	if (n >= BIG)
		return newseg(n);
	n = (n + 5) & ~1;		/* with the header, even */
	if (n < 8)
		n = 8;
	for (i = 0; i <= narena; ++i) {
		if (i == narena) {
			if (narena >= NARENA || !(a = newseg(ARENA)))
				return 0;
			arena[narena++] = a;
			SIZE(a) = 4;	/* never seg:0, a segment's own */
			USED(a) = 1;
			SIZE(a + 4) = ARENA - 4;
			USED(a + 4) = 0;
		}
		a = arena[i];
		e = a + ARENA;
		for (p = a; p != e; p += SIZE(p)) {
			if (USED(p))
				continue;
			while ((q = p + SIZE(p)) != e && !USED(q))
				SIZE(p) += SIZE(q);
			if (SIZE(p) < n)
				continue;
			if (SIZE(p) >= n + 8) {
				q = p + n;
				SIZE(q) = SIZE(p) - n;
				USED(q) = 0;
				SIZE(p) = n;
			}
			USED(p) = 1;
			return p + 4;
		}
	}
	return 0;
}

void free(p)
char *p;
{
	if (!p)
		return;
	if (!((unsigned)(unsigned long)p))
		freeseg(p);
	else
		USED(p - 4) = 0;
}

char *calloc(n, size)
unsigned n, size;
{
	char *p = malloc(n * size);

	if (p)
		memset(p, 0, n * size);
	return p;
}

/* qwl.lib's names */
char *_fmalloc(n)
unsigned n;
{
	return malloc(n);
}

void _ffree(p)
char *p;
{
	free(p);
}

/* C86's mark that a program uses floating point: qwl.lib has it */
int _fltused;

/* ---- strings ---- */

unsigned strlen(s)
char *s;
{
	unsigned n = 0;

	while (*s++)
		++n;
	return n;
}

char *strcpy(d, s)
char *d, *s;
{
	char *o = d;

	while ((*d++ = *s++) != 0)
		;
	return o;
}

char *strncpy(d, s, n)
char *d, *s;
unsigned n;
{
	char *o = d;

	while (n && *s) {
		*d++ = *s++;
		--n;
	}
	while (n--)
		*d++ = 0;
	return o;
}

char *strcat(d, s)
char *d, *s;
{
	strcpy(d + strlen(d), s);
	return d;
}

int strcmp(a, b)
char *a, *b;
{
	while (*a && *a == *b)
		++a, ++b;
	return (*a & 0xff) - (*b & 0xff);
}

char *strchr(s, c)
char *s;
int c;
{
	for (;; ++s) {
		if (*s == (char)c)
			return s;
		if (!*s)
			return 0;
	}
}

unsigned strspn(s, set)
char *s, *set;
{
	unsigned n = 0;

	while (s[n] && strchr(set, s[n]))
		++n;
	return n;
}

long strtol(s, end, base)
char *s, **end;
int base;
{
	long v = 0;
	int neg = 0, c;

	while (*s == ' ' || *s == '\t')
		++s;
	if (*s == '-' || *s == '+')
		neg = *s++ == '-';
	if ((base == 0 || base == 16) && *s == '0' && (s[1] | 32) == 'x') {
		s += 2;
		base = 16;
	}
	if (!base)
		base = *s == '0' ? 8 : 10;
	for (;; ++s) {
		c = *s;
		if (c >= '0' && c <= '9')
			c -= '0';
		else if ((c | 32) >= 'a' && (c | 32) <= 'z')
			c = (c | 32) - 'a' + 10;
		else
			break;
		if (c >= base)
			break;
		v = v * base + c;
	}
	if (end)
		*end = s;
	return neg ? -v : v;
}

int atoi(s)
char *s;
{
	return (int)strtol(s, (char **)0, 10);
}

/* the kinds of the characters, for qwl.lib (C86's ctype.h): 1 upper, 2
 * lower, 4 digit, 8 space, 0x80 hex digit. [0] is EOF's. Filled by
 * qstart() */
unsigned char _ctype[257];

/* ---- files and the console ---- */

/* the header of the messages to the file system and the devices */
typedef struct hdr {
	char type;			/* the answer's: its status */
	char a[4];
	char flags;
	char dev;
	char index[2];			/* place in the block, */
	char len[2];			/*  and the bytes in it */
	char drive, spare;
	char tid[2];
} Hdr;
#define W(x) (*(unsigned *)(x))
#define FILL 1
#define EMPTY 2
#define OPEN 3
#define CLOSE 4
#define SEARCH 27			/* GET_SEARCH_ORDER */
#define TRUNCATE 43
#define HERE 23				/* LSEEK, by 0: read the block again */
#define RETRY 0x40
#define DIRTY 0x10
#define ENDF 0x80

#define NFILE 6
static struct ofile {
	Hdr h;
	int used;			/* 1 open, 2: buf has the block */
	int dev;			/* a device: no blocks */
	int wr;
	unsigned tid;
	char *buf;			/* 512 bytes */
} of[NFILE];
FILE _iobs[NFILE];
int errno;

/* one message with the header and the block, both ways */
static int xfer(f, type, ns, nr)
struct ofile *f;
int type;
unsigned ns, nr;
{
	Mx s[2], r[2];

	f->h.type = type;
	MX(s[0], &f->h, sizeof(Hdr));
	MX(s[1], f->buf, ns);
	MX(r[0], &f->h, sizeof(Hdr));
	MX(r[1], f->buf, nr);
	if (sendm(f->tid, ns ? 2 : 1, nr ? 2 : 1, s, r) != f->tid)
		return -1;
	return f->h.type & 0xff;
}

/* open the path (in f->buf) at the task f->tid: 0, or the error */
static int try(f, mode, how)
struct ofile *f;
unsigned mode, how;
{
	int i, st;

	memset((char *)&f->h, 0, sizeof(Hdr));
	for (i = 0; i < 4; ++i) {
		W(f->h.tid) = f->tid;
		W(f->h.a) = mode;
		W(f->h.a + 2) = how;
		st = xfer(f, OPEN, strlen(f->buf) + 1, 512);
		if (st != RETRY)
			return st;
		f->tid = W(f->h.a + 2);	/* another task has it */
	}
	return -1;
}

/* open a file: how is "r" or "w". The number, or -1 */
static int qopen(name, wr)
char *name;
int wr;
{
	struct ofile *f;
	static int order[8];
	Mx s, r[2];
	char c;
	int i, k, st;
	unsigned mode = wr ? 2 : 1, how = wr ? 0 : 2;

	for (k = 0; k < NFILE && of[k].used; ++k)
		;
	if (k == NFILE)
		return -1;
	f = &of[k];
	if (!f->buf && !(f->buf = malloc(512)))
		return -1;
	if (*name == '[') {		/* a node: only this one */
		while (*name && *name++ != ']')
			;
	}
	f->dev = *name == '$';
	f->wr = wr;
	f->tid = f->dev ? 3 : 2;
	if (f->dev)
		how = 0;
	if (*name != '/') {
		strcpy(f->buf, name);
		st = try(f, mode, how);
	} else {			/* on the disks, in their order */
		c = SEARCH;
		MX(s, &c, 1);
		MX(r[0], &c, 1);
		MX(r[1], order, sizeof order);
		if (sendm(2, 1, 2, &s, r) != 2)
			return -1;
		for (i = 0, st = -1; i < 8 && st; ++i) {
			if (order[i] >= 0)	/* none, or another node */
				continue;
			f->tid = 2;
			f->buf[0] = '0' - order[i];
			f->buf[1] = ':';
			strcpy(f->buf + 2, name);
			st = try(f, mode, how);
		}
	}
	if (st) {
		errno = 2;
		return -1;
	}
	f->used = 1;
	if (wr && !f->dev)
		xfer(f, TRUNCATE, 512, 512);
	return k;
}

/* the block at the file's place, in buf */
static int block(f)
struct ofile *f;
{
	if (f->used == 2)
		return 0;
	W(f->h.a) = W(f->h.a + 2) = 0;
	f->h.flags &= ~0x20;
	f->used = 2;
	return xfer(f, HERE, 512, 512);
}

static int qread(k, p, n)
int k;
char *p;
unsigned n;
{
	struct ofile *f = &of[k];
	unsigned got = 0, i, m;

	if (!f->dev)
		block(f);
	while (got < n) {
		i = W(f->h.index);
		m = W(f->h.len);
		if (i >= m) {
			if (f->h.flags & ENDF)
				break;
			if (xfer(f, FILL, 0, f->dev ? 80 : 512) & 0x80)
				break;
			if (W(f->h.index) >= W(f->h.len))
				break;
			continue;
		}
		m -= i;
		if (m > n - got)
			m = n - got;
		memcpy(p + got, f->buf + i, m);
		W(f->h.index) = i + m;
		got += m;
		if (f->dev)
			break;
	}
	return got;
}

static int qwrite(k, p, n)
int k;
char *p;
unsigned n;
{
	struct ofile *f = &of[k];
	unsigned put = 0, i, m;

	if (f->dev) {
		while (put < n) {
			m = n - put > 80 ? 80 : n - put;
			memcpy(f->buf, p + put, m);
			W(f->h.len) = 80;
			W(f->h.index) = m;
			f->h.flags |= DIRTY;
			if (xfer(f, EMPTY, m, 0) > 1)
				return -1;
			put += m;
		}
		return put;
	}
	block(f);
	while (put < n) {
		i = W(f->h.index);
		if (i >= 512) {
			if (xfer(f, EMPTY, 512, 512))
				return -1;
			continue;
		}
		m = 512 - i;
		if (m > n - put)
			m = n - put;
		memcpy(f->buf + i, p + put, m);
		W(f->h.index) = i + m;
		if (W(f->h.len) < i + m)
			W(f->h.len) = i + m;
		f->h.flags |= DIRTY;
		put += m;
	}
	return put;
}

static int qclose(k)
int k;
{
	struct ofile *f = &of[k];
	int st = 0;

	if (f->wr && !f->dev && (f->h.flags & DIRTY))
		st = xfer(f, EMPTY, 512, 512);
	xfer(f, CLOSE, 512, 0);
	f->used = 0;
	return st ? -1 : 0;
}

int fflush(fp)
FILE *fp;
{
	int n = fp->pos;

	if (fp->mode != 2 || !n)
		return 0;
	fp->pos = 0;
	return qwrite(fp->fd, (char *)fp->buf, n) == n ? 0 : EOF;
}

static FILE *openat(i, name, mode)
int i;
char *name, *mode;
{
	int k;
	FILE *fp = &_iobs[i];

	if (!fp->buf && !(fp->buf = (unsigned char *)malloc(512)))
		return 0;
	k = qopen(name, *mode == 'w');
	if (k < 0)
		return 0;
	fp->fd = k;
	fp->pos = fp->len = fp->eof = 0;
	fp->mode = *mode == 'w' ? 2 : 1;
	return fp;
}

FILE *fopen(name, mode)
char *name, *mode;
{
	int i;

	for (i = 3; i < NFILE; ++i)	/* 0 to 2: standard input ... */
		if (!_iobs[i].mode)
			return openat(i, name, mode);
	return 0;
}

int fclose(fp)
FILE *fp;
{
	int r = fflush(fp);

	if (qclose(fp->fd))
		r = EOF;
	fp->mode = 0;
	return r;
}

int fputc(c, fp)
int c;
FILE *fp;
{
	if (fp->mode != 2)
		return EOF;
	fp->buf[fp->pos++] = c;
	if (fp->pos == 512 || c == '\n')
		if (fflush(fp))
			return EOF;
	return c;
}

int fputs(s, fp)
char *s;
FILE *fp;
{
	while (*s)
		if (fputc(*s++, fp) == EOF)
			return EOF;
	return 0;
}

int fwrite(p, size, n, fp)
char *p;
int size, n;
FILE *fp;
{
	unsigned b = (unsigned)size * n;

	if (fp->mode != 2 || fflush(fp))
		return 0;
	return qwrite(fp->fd, p, b) == b ? n : 0;
}

/* C86's own, which qwl.lib calls: n bytes; how many it did */
int fget(p, n, fp)
char *p;
unsigned n;
FILE *fp;
{
	return fp->mode == 1 ? qread(fp->fd, p, n) : 0;
}

int fput(p, n, fp)
char *p;
unsigned n;
FILE *fp;
{
	return fwrite(p, 1, n, fp);
}

int fgetc(fp)
FILE *fp;
{
	char c;

	return fget(&c, 1, fp) == 1 ? c & 0377 : EOF;
}

/* what qwl.lib calls for saved pictures, which Archaic never has */
int fseek(fp, off, from)
FILE *fp;
long off;
int from;
{
	return -1;
}

int access(name, mode)
char *name;
int mode;
{
	return -1;
}

int remove(name)
char *name;
{
	return -1;
}

char *full_path(name, buf)
char *name, *buf;
{
	return strcpy(buf, name);
}

int createv()
{
	return 0;
}

/* ---- printf ---- */

static void outc(d, c)
char **d;
int c;
{
	*(*d)++ = c;
}

int vsprintf(s, f, ap)
char *s, *f, *ap;
{
	static char num[40];
	char *o = s, *p;
	int c, left, zero, wide, prec, lng, neg, n;
	unsigned long v;
	unsigned base;

	while ((c = *f++) != 0) {
		if (c != '%') {
			outc(&o, c);
			continue;
		}
		left = zero = wide = lng = neg = 0;
		prec = -1;
		for (;; ++f) {
			if (*f == '-')
				left = 1;
			else if (*f == '0')
				zero = 1;
			else if (*f != '+' && *f != ' ' && *f != '#')
				break;
		}
		if (*f == '*') {
			wide = *(int *)ap;
			ap += sizeof(int);
			++f;
		} else
			while (*f >= '0' && *f <= '9')
				wide = wide * 10 + *f++ - '0';
		if (*f == '.') {
			++f;
			prec = 0;
			if (*f == '*') {
				prec = *(int *)ap;
				ap += sizeof(int);
				++f;
			} else
				while (*f >= '0' && *f <= '9')
					prec = prec * 10 + *f++ - '0';
		}
		if (*f == 'l') {
			lng = 1;
			++f;
		}
		c = *f++;
		if (!c)
			break;
		if (c == 's') {
			p = *(char **)ap;
			ap += sizeof(char *);
			if (!p)
				p = "(null)";
			for (n = 0; p[n] && (prec < 0 || n < prec); ++n)
				;
		} else if (c == 'c') {
			num[0] = *(int *)ap;
			ap += sizeof(int);
			p = num;
			n = 1;
		} else if (c == 'd' || c == 'i' || c == 'u' || c == 'x' ||
			c == 'X' || c == 'o') {
			if (lng) {
				v = *(unsigned long *)ap;
				ap += sizeof(long);
			} else {
				if (c == 'd' || c == 'i')
					v = (long)*(int *)ap;
				else
					v = *(unsigned *)ap;
				ap += sizeof(int);
			}
			if ((c == 'd' || c == 'i') && (long)v < 0) {
				neg = 1;
				v = -(long)v;
			}
			base = c == 'o' ? 8 : c == 'x' || c == 'X' ? 16 : 10;
			p = num + sizeof num;
			n = 0;
			do {
				*--p = "0123456789abcdef"[(unsigned)(v % base)];
				v /= base;
				++n;
			} while (v);
			while (n < prec && n < 30) {
				*--p = '0';
				++n;
			}
			if (neg && zero && !left) {
				outc(&o, '-');
				--wide;
			} else if (neg) {
				*--p = '-';
				++n;
			}
		} else {
			num[0] = c;
			p = num;
			n = 1;
		}
		if (!left)
			for (; wide > n; --wide)
				outc(&o, zero && c != 's' ? '0' : ' ');
		wide -= n;
		while (n-- > 0)
			outc(&o, *p++);
		for (; left && wide > 0; --wide)
			outc(&o, ' ');
	}
	*o = 0;
	return (int)(o - s);
}

int sprintf(char *s, char *f, ...)
{
	return vsprintf(s, f, (char *)(&f + 1));
}

static char pbuf[1100];

int fprintf(FILE *fp, char *f, ...)
{
	int n = vsprintf(pbuf, f, (char *)(&f + 1));

	fputs(pbuf, fp);
	return n;
}

int printf(char *f, ...)
{
	int n = vsprintf(pbuf, f, (char *)(&f + 1));

	fputs(pbuf, stdout);
	return n;
}

/* ---- the start and the end ---- */

/* argv is as the loader made it: after its argc names come those of
 * standard input, output and error, 0 for the terminal */
char **qstart(argc, argv)
int argc;
char **argv;
{
	static char tty[8];
	char *name;
	int i;
	unsigned t;

	if (Cmd_flags & 4) {		/* the shell passes its terminal on: */
		for (i = 0, t = 3; i < 4; ++i) {
			tty[0] = 19;	/* INHERIT_DEVICE */
			tty[1] = My_tty;
			send(t, tty, tty, 2, 6);
			if (tty[0] != RETRY)
				break;
			t = *(unsigned *)(tty + 3);
		}
	}
	sprintf(tty, "$tty%d", My_tty);
	for (i = 0; i < 3; ++i) {
		name = argv[argc + i];
		if (!name)
			name = tty;
		if (*name == '>')
			++name;
		/* not $tty for reading: Archaic does not read it, and an open
		 * takes the keys from QNX Windows, when its menu starts us */
		if (i || name != tty)
			openat(i, name, i ? "w" : "r");
	}
	for (i = 0; i < 256; ++i)
		_ctype[i + 1] = (i >= 'A' && i <= 'Z' ? 1 : 0) |
			(i >= 'a' && i <= 'z' ? 2 : 0) |
			(i >= '0' && i <= '9' ? 0x84 : 0) |
			((i | 32) >= 'a' && (i | 32) <= 'f' ? 0x80 : 0) |
			(i == ' ' || (i >= 9 && i <= 13) || i == '\n' ? 8 : 0);
	argv[argc] = 0;
	return argv;
}

void exit(n)
int n;
{
	int i;

	for (i = 0; i < NFILE; ++i)
		if (_iobs[i].mode)
			fclose(&_iobs[i]);
	Exc_permit[0] = Exc_permit[1] = 0;
	Exit_status = n;
	set_exception(My_tid, 1 << 14, 0);	/* EXC_TERM */
	for (;;)
		delay(20);
}
