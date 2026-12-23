/* nqnx2.c - Archaic's network on QNX 2: TCP through SpiderTCP, from the
 * TCP/IP package for QNX 2. Its libraries (libsocket) are for programs
 * with the small data model, so this talks to the server itself.
 *
 * SpiderTCP is a task with the name "STCP" (or $STCP). It has STREAMS:
 * a message to it is a header of 24 bytes, then the control part, then
 * the data, and it answers with the same header. In the header: the
 * type at 0, errno at 4 (0 to it), the stream's number at 6, this task
 * at 8, a flag at 10, the length of the control part at 12 and of the
 * data at 14.
 */
#include "archaic.h"
#include <stdlib.h>
#include "qnxlib.h"

#define HDR 24
#define W(x) (*(unsigned *)(x))
#define M_PUT 0x65		/* write, or an ioctl */
#define M_OPEN 0x67
#define M_GET 0x69
#define M_CLOSE 0x6c
#define M_POLL 0x78
#define TCP_BIND 0x5362		/* the ioctls of /dev/tcp */
#define TCP_CONNECT 0x5363
#define POLLIN 1
#define POLLHUP 0x10

static unsigned srv;		/* the server */
static int sid;			/* the stream, -1 if none */
static int iocid;
static char m[HDR + 32];
static char big[0x658];		/* the answer to open */

static void head(type, clen, dlen)
int type, clen, dlen;
{
	pic_wipe((unsigned char *)m, (long)sizeof m);
	m[0] = type;
	W(m + 6) = sid;
	W(m + 8) = My_tid;
	W(m + 12) = clen;
	W(m + 14) = dlen;
}

/* send m and the data d, get m and the data r: 0, or the errno */
static int ask(n, d, dn, r, rn)
int n, dn, rn;
char *d, *r;
{
	Mx s[2], a[2];

	MX(s[0], m, n);
	MX(s[1], d, dn);
	MX(a[0], m, n);
	MX(a[1], r, rn);
	if (sendm(srv, dn ? 2 : 1, rn ? 2 : 1, s, a) != srv)
		return 5;
	return W(m + 4);
}

/* a STREAMS ioctl with the data d (n bytes, both ways): 0 or errno */
static int ioc(cmd, d, n, secs)
int cmd, n, secs;
char *d;
{
	int e;

	head(M_PUT, 14, n);
	W(m + 10) = 14;
	W(m + 20) = secs;
	W(m + HDR) = cmd;
	W(m + HDR + 6) = ++iocid;
	W(m + HDR + 8) = n;
	e = ask(HDR + 14, d, n, d, n);
	if (e)
		return e;
	if (W(m + 10) == 0x81)
		return 0;
	e = W(m + HDR + 10);
	return e ? e : 5;
}

static void bye(e, err, host)
int e;
char *err, *host;
{
	if (e == 61 || e == 111 || e == 146)
		sprintf(err, "%.60s refuses the connection", host);
	else
		sprintf(err, "can't connect to %.60s (error %d)", host, e);
}

/* a.b.c.d to 4 bytes: 1, or 0 if it is a name */
static int dotted(s, a)
char *s;
unsigned char *a;
{
	int i, v;

	for (i = 0; i < 4; ++i) {
		if (*s < '0' || *s > '9')
			return 0;
		for (v = 0; *s >= '0' && *s <= '9'; ++s)
			v = v * 10 + *s - '0';
		a[i] = v;
		if (*s != (i < 3 ? '.' : 0) && !(i == 3 && *s <= ' '))
			return 0;
		++s;
	}
	return 1;
}

/* a name in SpiderTCP's list of hosts: "10.0.2.2 name other # comment" */
static int lookup(name, a)
char *name;
unsigned char *a;
{
	static char ln[200], one[64];
	static char *file[] = { "/etc/hosts", "/config/hosts", 0 };
	FILE *fp;
	char c, *p;
	int i, n, k;

	for (i = 0; file[i]; ++i) {
		fp = fopen(file[i], "r");
		if (!fp)
			continue;
		for (n = 0; fget(&c, 1, fp) == 1;) {
			if (c != '\n' && c != LF) {
				if (n < (int)sizeof ln - 1)
					ln[n++] = c;
				continue;
			}
			ln[n] = 0;
			n = 0;
			for (p = ln; *p > ' ' && *p != '#'; ++p)
				;
			while (*p && *p != '#') {
				while (*p == ' ' || *p == '\t')
					++p;
				for (k = 0; *p > ' ' && *p != '#'; ++p)
					if (k < (int)sizeof one - 1)
						one[k++] = *p;
				one[k] = 0;
				if (k && strieq(one, name) && dotted(ln, a)) {
					fclose(fp);
					return 1;
				}
				if (*p && *p != ' ' && *p != '\t')
					break;
			}
		}
		fclose(fp);
	}
	return 0;
}

int n_open(host, port, err)
char *host, *err;
int port;
{
	static unsigned char sa[16];
	char *name;
	int e;

	pic_wipe(sa, (long)sizeof sa);
	if (!dotted(host, sa + 4) && !lookup(host, sa + 4)) {
		sprintf(err, "%.60s is not in /etc/hosts", host);
		return -1;
	}
	W(sa) = 2;			/* AF_INET */
	sa[2] = port >> 8;
	sa[3] = port;
	if (!srv) {
		name = getenv("STCP");
		srv = name_locate(name && *name ? name : "STCP", My_nid, 0x1400);
		if (!srv) {
			sprintf(err, "SpiderTCP is not running");
			return -1;
		}
	}
	sid = 0;
	head(M_OPEN, 9, 0);
	pic_copy((unsigned char *)m + HDR, (unsigned char *)"/dev/tcp", 9L);
	pic_copy((unsigned char *)big, (unsigned char *)m, (long)HDR + 9);
	if (send(srv, big, big, HDR + 9, (int)sizeof big) != srv) {
		srv = 0;
		sprintf(err, "SpiderTCP does not answer");
		return -1;
	}
	if (W(big + 4)) {
		sprintf(err, "SpiderTCP: no socket (error %d)", W(big + 4));
		return -1;
	}
	sid = W(big + 6);
	e = ioc(TCP_CONNECT, (char *)sa, 16, 30);
	if (e) {
		n_close(sid);
		bye(e, err, host);
		return -1;
	}
	return 3;
}

int n_read(h, buf, n, wait)
int h, n, wait;
char *buf;
{
	int e;

	head(M_POLL, 0, 8);
	W(m + 10) = 1;
	W(m + HDR) = sid;
	W(m + HDR + 2) = POLLIN;
	W(m + HDR + 6) = wait ? 50 : 0;	/* ms */
	e = ask(HDR + 8, (char *)0, 0, (char *)0, 0);
	if (e)
		return -1;
	e = W(m + HDR + 4);
	if (!e)
		return -2;
	if (!(e & (POLLIN | POLLHUP)))
		return -1;
	if (n > 4096)
		n = 4096;
	head(M_GET, 0, n);
	if (ask(HDR, (char *)0, 0, buf, n))
		return -1;
	return W(m + 14);
}

int n_write(h, buf, n)
int h, n;
char *buf;
{
	int k;

	while (n > 0) {
		k = n > 1024 ? 1024 : n;
		head(M_PUT, -1, k);
		if (ask(HDR, buf, k, (char *)0, 0))
			return -1;
		buf += k;
		n -= k;
	}
	return 0;
}

void n_close(h)
int h;
{
	head(M_CLOSE, 0, 0);
	pic_copy((unsigned char *)big, (unsigned char *)m, (long)HDR);
	send(srv, big, big, HDR, (int)sizeof big);
	sid = -1;
}
