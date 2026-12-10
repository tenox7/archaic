/* nslip.c - Archaic's network on a serial line, for a system with a
 * serial port and no TCP/IP of its own: OS/2 Warp for the PowerPC.
 * Archaic has its own SLIP, IP, UDP (for DNS) and TCP here. http.c
 * opens one connection at a time, so the TCP part stays small.
 *
 * The other end of the line: a SLIP bridge on the host, such as
 * slirpbridge (libslirp, QEMU's user network). Archaic is 10.0.2.15, the
 * gateway (the host) 10.0.2.2, DNS 10.0.2.3, as in QEMU's user network.
 *
 *   $SLIPCOM   the serial port (default COM2: COM1 is the console)
 *   $SLIPBAUD  its speed (default 115200)
 *   $SLIPIP    Archaic's address (default 10.0.2.15)
 *   $SLIPDNS   the name server (default 10.0.2.3)
 *
 * The line: SLIP (RFC 1055), packets of 576 bytes at most. TCP: one
 * connection, segments of 536 bytes, a window of what the buffer has
 * free (and not more than the serial driver's queue holds). A segment
 * that comes out of order is dropped (the other end sends it again).
 * Each new connection gets a new local port; a segment for an old one
 * gets a reset.
 *
 * The serial port's calls are at the end, one part for each system
 * (s_open, s_read, s_write, s_ms, s_nap). The port stays open until
 * Archaic ends.
 */
#include "archaic.h"
#ifdef NOPROTO
char *getenv();
#else
#include <stdlib.h>
#endif

#define S_END 0300		/* SLIP */
#define S_ESC 0333
#define S_EEND 0334
#define S_EESC 0335
#define MTU 576
#define MSS 536
#define RBUF 16384		/* TCP: what came, for n_read */
#define SBUF 4096		/* TCP: what goes, until it is acked */
#define CWAIT 20000L		/* ms to connect */
#define RTO 1000L		/* ms before a segment goes again, at first */
#define SQ(x) ((x) & 0xffffffffL)	/* sequence numbers: 32 bits */

#define T_CLOSED 0		/* TCP states */
#define T_SYN 1			/*  SYN sent */
#define T_EST 2			/*  connected */
#define T_DONE 3		/*  reset, or both FINs */

#define F_FIN 1
#define F_SYN 2
#define F_RST 4
#define F_PSH 8
#define F_ACK 16

static int s_open P((char *port, long baud));
static int s_read P((unsigned char *buf, int n));
static int s_write P((unsigned char *buf, int n));
static long s_ms P((void));
static void s_nap P((void));
static int s_queue;		/* the driver's receive queue, 0 if not known */

static int sopen;		/* the port is open */
static unsigned char myip[4] = { 10, 0, 2, 15 };
static unsigned char dnsip[4] = { 10, 0, 2, 3 };
static unsigned char rip[4];	/* the server's address */
static unsigned int lport = 1024, rport;
static unsigned long iss, snd_una, snd_nxt, rcv_nxt;
static int state, gotfin, rst;
static unsigned int swnd = MSS;	/* the server's window */
static long tsent, rto = RTO;	/* when snd_una's data went, the timeout */
static unsigned int ipid;

static unsigned char rbuf[RBUF];	/* bytes for n_read */
static long rhead, rlen;
static unsigned char sbuf[SBUF];	/* bytes from snd_una on */
static int slen;
static unsigned int lastwin;	/* the window in our last segment */

static unsigned char inp[MTU + 64];	/* a packet that comes */
static int inl, inesc, inbad;
static unsigned char outp[MTU];		/* a packet that goes */
static unsigned char line[2 * MTU + 2];	/* the packet, SLIP-coded */
static unsigned char sio[512];		/* from the port */

static unsigned char dnsans[4];	/* DNS: the address found */
static int dnsok;
static unsigned int dnsid;

/* ---------- small helpers ---------- */

static unsigned int get16(p)
unsigned char *p;
{
	return ((unsigned int)p[0] << 8) | p[1];
}

static unsigned long get32(p)
unsigned char *p;
{
	return ((unsigned long)p[0] << 24) | ((unsigned long)p[1] << 16) |
		((unsigned long)p[2] << 8) | p[3];
}

static void put16(p, v)
unsigned char *p;
unsigned int v;
{
	p[0] = (unsigned char)(v >> 8);
	p[1] = (unsigned char)v;
}

static void put32(p, v)
unsigned char *p;
unsigned long v;
{
	p[0] = (unsigned char)(v >> 24);
	p[1] = (unsigned char)(v >> 16);
	p[2] = (unsigned char)(v >> 8);
	p[3] = (unsigned char)v;
}

/* the one's complement sum of n bytes, added to sum */
static unsigned long csum(p, n, sum)
unsigned char *p;
int n;
unsigned long sum;
{
	while (n > 1) {
		sum += ((unsigned long)p[0] << 8) | p[1];
		p += 2;
		n -= 2;
	}
	if (n > 0)
		sum += (unsigned long)p[0] << 8;
	return sum;
}

static unsigned int cfold(sum)
unsigned long sum;
{
	while (sum >> 16)
		sum = (sum & 0xffffL) + (sum >> 16);
	return (unsigned int)(~sum & 0xffffL);
}

/* the TCP and UDP pseudo header */
static unsigned long pseudo(src, dst, proto, len)
unsigned char *src, *dst;
int proto, len;
{
	unsigned long s = 0;

	s = csum(src, 4, s);
	s = csum(dst, 4, s);
	return s + proto + len;
}

static int same4(a, b)
unsigned char *a, *b;
{
	return a[0] == b[0] && a[1] == b[1] && a[2] == b[2] && a[3] == b[3];
}

static void copy4(d, s)
unsigned char *d, *s;
{
	d[0] = s[0];
	d[1] = s[1];
	d[2] = s[2];
	d[3] = s[3];
}

/* "10.0.2.2" to 4 bytes; 0 if s is not an address */
static int parseip(s, a)
char *s;
unsigned char *a;
{
	int i, v, d;

	for (i = 0; i < 4; ++i) {
		for (v = 0, d = 0; *s >= '0' && *s <= '9'; ++s, ++d)
			v = v * 10 + *s - '0';
		if (!d || v > 255)
			return 0;
		a[i] = (unsigned char)v;
		if (i < 3 && *s++ != '.')
			return 0;
	}
	return *s == 0;
}

/* how long since t, in ms */
static long since(t)
long t;
{
	long d = s_ms() - t;

	return d < 0 ? d + 0x40000000L : d;
}

/* ---------- SLIP ---------- */

static void slip_out(p, n)
unsigned char *p;
int n;
{
	int i, k = 0;

	line[k++] = S_END;
	for (i = 0; i < n; ++i) {
		if (p[i] == S_END) {
			line[k++] = S_ESC;
			line[k++] = S_EEND;
		} else if (p[i] == S_ESC) {
			line[k++] = S_ESC;
			line[k++] = S_EESC;
		} else
			line[k++] = p[i];
	}
	line[k++] = S_END;
	s_write(line, k);
}

static void ip_in P((unsigned char *p, int n));

/* take what the port has; packets go to ip_in. 1 if bytes came */
static int slip_poll()
{
	int n, i, c, got = 0;

	if (!sopen)
		return 0;
	while ((n = s_read(sio, (int)sizeof sio)) > 0) {
		got = 1;
		for (i = 0; i < n; ++i) {
			c = sio[i];
			if (c == S_END) {
				if (inl > 0 && !inbad)
					ip_in(inp, inl);
				inl = inesc = inbad = 0;
				continue;
			}
			if (inesc) {
				inesc = 0;
				if (c == S_EEND)
					c = S_END;
				else if (c == S_EESC)
					c = S_ESC;
			} else if (c == S_ESC) {
				inesc = 1;
				continue;
			}
			if (inl < (int)sizeof inp)
				inp[inl++] = (unsigned char)c;
			else
				inbad = 1;
		}
	}
	return got;
}

/* ---------- IP ---------- */

/* the packet in outp, with len bytes of payload at outp + 20 */
static void ip_out(proto, dst, len)
int proto, len;
unsigned char *dst;
{
	unsigned char *p = outp;

	p[0] = 0x45;
	p[1] = 0;
	put16(p + 2, (unsigned int)(20 + len));
	put16(p + 4, ++ipid);
	put16(p + 6, 0x4000);	/* don't fragment */
	p[8] = 64;
	p[9] = (unsigned char)proto;
	put16(p + 10, 0);
	copy4(p + 12, myip);
	copy4(p + 16, dst);
	put16(p + 10, cfold(csum(p, 20, 0L)));
	slip_out(p, 20 + len);
}

static void tcp_in P((unsigned char *src, unsigned char *p, int n));
static void udp_in P((unsigned char *src, unsigned char *p, int n));
static void icmp_in P((unsigned char *p, int n));

static void ip_in(p, n)
unsigned char *p;
int n;
{
	int hl, tl;

	if (n < 20 || (p[0] >> 4) != 4)
		return;
	hl = (p[0] & 15) * 4;
	tl = (int)get16(p + 2);
	if (hl < 20 || tl < hl || tl > n || cfold(csum(p, hl, 0L)) != 0)
		return;
	if (!same4(p + 16, myip) || (get16(p + 6) & 0x3fff))
		return;		/* not ours, or a fragment */
	switch (p[9]) {
	case 6:
		tcp_in(p + 12, p + hl, tl - hl);
		break;
	case 17:
		udp_in(p + 12, p + hl, tl - hl);
		break;
	case 1:
		icmp_in(p + hl, tl - hl);
		break;
	}
}

/* ICMP: echo requests get their answer; "unreachable" for our
 * connection ends it */
static void icmp_in(p, n)
unsigned char *p;
int n;
{
	unsigned char *q;

	if (n < 8 || cfold(csum(p, n, 0L)) != 0)
		return;
	if (p[0] == 8 && n <= MTU - 20) {
		q = outp + 20;
		pic_copy(q, p, (long)n);
		q[0] = 0;
		put16(q + 2, 0);
		put16(q + 2, cfold(csum(q, n, 0L)));
		ip_out(1, inp + 12, n);
		return;
	}
	if (p[0] == 3 && n >= 8 + 20 + 4 && state == T_SYN &&
		same4(p + 8 + 16, rip) && get16(p + 8 + 20) == lport) {
		state = T_DONE;
		rst = 2;
	}
}

/* ---------- UDP: DNS ---------- */

static void udp_out(dst, sp, dp, d, n)
unsigned char *dst, *d;
unsigned int sp, dp;
int n;
{
	unsigned char *u = outp + 20;

	put16(u, sp);
	put16(u + 2, dp);
	put16(u + 4, (unsigned int)(8 + n));
	put16(u + 6, 0);
	pic_copy(u + 8, d, (long)n);
	put16(u + 6, cfold(csum(u, 8 + n, pseudo(myip, dst, 17, 8 + n))));
	ip_out(17, dst, 8 + n);
}

static unsigned char dq[300];	/* the question */

static void dns_send(name)
char *name;
{
	char *s;
	int k = 12, n, i;

	for (i = 0; i < 12; ++i)
		dq[i] = 0;
	put16(dq, dnsid);
	dq[2] = 1;		/* recursion desired */
	dq[5] = 1;		/* one question */
	for (s = name; *s && k < 280;) {
		for (n = 0; s[n] && s[n] != '.'; ++n)
			;
		if (n > 63)
			n = 63;
		dq[k++] = (unsigned char)n;
		for (i = 0; i < n; ++i)
			dq[k++] = (unsigned char)s[i];
		s += n;
		if (*s == '.')
			++s;
	}
	dq[k++] = 0;
	put16(dq + k, 1);	/* A */
	put16(dq + k + 2, 1);	/* IN */
	udp_out(dnsip, 1053, 53, dq, k + 4);
}

/* skip a name in a DNS message */
static int skipname(m, n, k)
unsigned char *m;
int n, k;
{
	while (k < n) {
		if (m[k] == 0)
			return k + 1;
		if ((m[k] & 0xc0) == 0xc0)
			return k + 2;
		k += m[k] + 1;
	}
	return n;
}

static void udp_in(src, p, n)
unsigned char *src, *p;
int n;
{
	unsigned char *m = p + 8;
	int k, i, an, ml;

	if (n < 8 || get16(p + 2) != 1053 || get16(p) != 53 || !same4(src, dnsip))
		return;
	ml = n - 8;
	if (ml < 12 || get16(m) != dnsid || !(m[2] & 0x80))
		return;
	if ((m[3] & 15) != 0) {	/* the name is not there */
		dnsok = -1;
		return;
	}
	an = (int)get16(m + 6);
	k = skipname(m, ml, 12) + 4;
	for (i = 0; i < an && k + 10 <= ml; ++i) {
		k = skipname(m, ml, k);
		if (k + 10 > ml)
			break;
		if (get16(m + k) == 1 && get16(m + k + 8) == 4 && k + 14 <= ml) {
			copy4(dnsans, m + k + 10);
			dnsok = 1;
			return;
		}
		k += 10 + (int)get16(m + k + 8);
	}
	dnsok = -1;
}

/* the address of host: 1 found, 0 not, -1 stopped */
static int resolve(host, a, err)
char *host, *err;
unsigned char *a;
{
	long t;
	int tries;

	if (parseip(host, a))
		return 1;
	dnsok = 0;
	for (tries = 0; tries < 3; ++tries) {
		dnsid = (unsigned int)(s_ms() & 0xffff) ^ 0x5a5a;
		dns_send(host);
		t = s_ms();
		while (since(t) < 2000L && !dnsok) {
			if (!slip_poll())
				s_nap();
			if (ui_poll()) {
				sprintf(err, "stopped");
				return -1;
			}
		}
		if (dnsok)
			break;
	}
	if (dnsok == 1) {
		copy4(a, dnsans);
		return 1;
	}
	sprintf(err, dnsok ? "unknown host %.60s" : "no answer from DNS for %.60s",
		host);
	return 0;
}

/* ---------- TCP ---------- */

/* the window we have: the free room, and not more than the serial
 * driver holds */
static unsigned int rwin()
{
	long w = RBUF - rlen;

	if (s_queue > MTU && w > s_queue - 64)
		w = s_queue - 64;
	if (w > 65535L)
		w = 65535L;
	return w < 0 ? 0 : (unsigned int)w;
}

/* a segment: flags, from sequence number seq, n bytes of d */
static void tcp_seg(flags, seq, d, n)
int flags, n;
unsigned long seq;
unsigned char *d;
{
	unsigned char *t = outp + 20;
	int hl = flags & F_SYN ? 24 : 20;

	put16(t, lport);
	put16(t + 2, rport);
	put32(t + 4, seq);
	put32(t + 8, flags & F_ACK ? rcv_nxt : 0L);
	t[12] = (unsigned char)((hl / 4) << 4);
	t[13] = (unsigned char)flags;
	lastwin = rwin();
	put16(t + 14, lastwin);
	put16(t + 16, 0);
	put16(t + 18, 0);
	if (flags & F_SYN) {	/* our MSS */
		t[20] = 2;
		t[21] = 4;
		put16(t + 22, MSS);
	}
	if (n > 0)
		pic_copy(t + hl, d, (long)n);
	put16(t + 16, cfold(csum(t, hl + n, pseudo(myip, rip, 6, hl + n))));
	ip_out(6, rip, hl + n);
}

/* a reset for a segment of no connection of ours */
static void tcp_reset(src, t, n)
unsigned char *src, *t;
int n;
{
	unsigned char *o = outp + 20;
	int hl = (t[12] >> 4) * 4, fl = t[13];
	unsigned long seq, ack;

	if (fl & F_RST)
		return;
	seq = fl & F_ACK ? get32(t + 8) : 0L;
	ack = get32(t + 4) + (n - hl) + (fl & F_SYN ? 1 : 0) + (fl & F_FIN ? 1 : 0);
	put16(o, get16(t + 2));
	put16(o + 2, get16(t));
	put32(o + 4, seq);
	put32(o + 8, ack);
	o[12] = 0x50;
	o[13] = F_RST | F_ACK;
	put16(o + 14, 0);
	put16(o + 16, 0);
	put16(o + 18, 0);
	put16(o + 16, cfold(csum(o, 20, pseudo(myip, src, 6, 20))));
	ip_out(6, src, 20);
}

/* send what the window takes, from snd_nxt */
static void tcp_output()
{
	long off, n, inflight;

	if (state != T_EST)
		return;
	for (;;) {
		off = (long)SQ(snd_nxt - snd_una);
		n = slen - off;
		inflight = off;
		if (n <= 0 || inflight >= (long)swnd)
			return;
		if (n > MSS)
			n = MSS;
		if (n > (long)swnd - inflight)
			n = (long)swnd - inflight;
		if (snd_nxt == snd_una)
			tsent = s_ms();
		tcp_seg(F_ACK | F_PSH, snd_nxt, sbuf + off, (int)n);
		snd_nxt = SQ(snd_nxt + n);
	}
}

/* again what was not acked, after its time */
static void tcp_timer()
{
	if (state == T_SYN && since(tsent) >= rto) {
		tcp_seg(F_SYN, iss, (unsigned char *)0, 0);
		tsent = s_ms();
		if (rto < 8000L)
			rto *= 2;
		return;
	}
	if (state == T_EST && snd_una != snd_nxt && since(tsent) >= rto) {
		snd_nxt = snd_una;
		if (rto < 8000L)
			rto *= 2;
		tcp_output();
	}
}

static void tcp_in(src, t, n)
unsigned char *src, *t;
int n;
{
	int hl, fl, dl, i;
	unsigned long seq, ack, a;
	unsigned char *d;

	if (n < 20 || cfold(csum(t, n, pseudo(src, myip, 6, n))) != 0)
		return;
	hl = (t[12] >> 4) * 4;
	if (hl < 20 || hl > n)
		return;
	if (state == T_CLOSED || get16(t + 2) != lport || get16(t) != rport ||
		!same4(src, rip)) {
		tcp_reset(src, t, n);
		return;
	}
	fl = t[13];
	seq = get32(t + 4);
	ack = get32(t + 8);
	d = t + hl;
	dl = n - hl;
	if (fl & F_RST) {
		if (state == T_SYN && !((fl & F_ACK) && ack == SQ(iss + 1)))
			return;
		state = T_DONE;
		rst = 1;
		return;
	}
	if (state == T_SYN) {
		if ((fl & (F_SYN | F_ACK)) != (F_SYN | F_ACK) || ack != SQ(iss + 1))
			return;
		rcv_nxt = SQ(seq + 1);
		snd_una = snd_nxt = SQ(iss + 1);
		swnd = get16(t + 14);
		state = T_EST;
		rto = RTO;
		tcp_seg(F_ACK, snd_nxt, (unsigned char *)0, 0);
		return;
	}
	if (state != T_EST)
		return;
	/* what they acked of ours */
	if (fl & F_ACK) {
		a = SQ(ack - snd_una);
		if (a > 0 && a <= SQ(snd_nxt - snd_una)) {
			for (i = (int)a; i < slen; ++i)
				sbuf[i - (int)a] = sbuf[i];
			slen -= (int)a;
			snd_una = ack;
			rto = RTO;
			tsent = s_ms();
		}
		swnd = get16(t + 14);
	}
	/* the data: only the next bytes, in order */
	if (dl > 0 || (fl & F_FIN)) {
		if (seq != rcv_nxt || gotfin) {
			tcp_seg(F_ACK, snd_nxt, (unsigned char *)0, 0);
			return;
		}
		if ((long)dl > RBUF - rlen)
			dl = (int)(RBUF - rlen);	/* past our window: later */
		for (i = 0; i < dl; ++i)
			rbuf[(rhead + rlen + i) % RBUF] = d[i];
		rlen += dl;
		rcv_nxt = SQ(rcv_nxt + dl);
		if ((fl & F_FIN) && dl == n - hl) {
			rcv_nxt = SQ(rcv_nxt + 1);
			gotfin = 1;
		}
		tcp_seg(F_ACK, snd_nxt, (unsigned char *)0, 0);
	}
	tcp_output();
}

/* ---------- Archaic's calls ---------- */

static int portup(err)
char *err;
{
	char *s;
	long baud = 115200L;

	if (sopen)
		return 0;
	if ((s = getenv("SLIPIP")) != 0)
		parseip(s, myip);
	if ((s = getenv("SLIPDNS")) != 0)
		parseip(s, dnsip);
	if ((s = getenv("SLIPBAUD")) != 0 && *s)
		baud = atol(s);
	s = getenv("SLIPCOM");
	if (!s || !*s)
		s = "COM2";
	if (s_open(s, baud) < 0) {
		sprintf(err, "can't open the serial port %.20s", s);
		return -1;
	}
	sopen = 1;
	lport = 1024 + (unsigned int)(s_ms() % 20000L);
	return 0;
}

int n_open(host, port, err)
char *host, *err;
int port;
{
	long t;
	int r;

	if (portup(err) < 0)
		return -1;
	slip_poll();
	r = resolve(host, rip, err);
	if (r <= 0)
		return -1;
	if (++lport > 60000)
		lport = 1024;
	rport = (unsigned int)port;
	iss = SQ((unsigned long)s_ms() << 7);
	snd_una = snd_nxt = iss;
	rcv_nxt = 0;
	rhead = rlen = 0;
	slen = 0;
	gotfin = rst = 0;
	swnd = MSS;
	rto = RTO;
	state = T_SYN;
	tcp_seg(F_SYN, iss, (unsigned char *)0, 0);
	tsent = t = s_ms();
	while (state == T_SYN) {
		if (since(t) > CWAIT) {
			sprintf(err, "no answer");
			state = T_CLOSED;
			return -1;
		}
		if (!slip_poll())
			s_nap();
		tcp_timer();
		if (ui_poll()) {
			sprintf(err, "stopped");
			state = T_CLOSED;
			return -1;
		}
	}
	if (state != T_EST) {
		sprintf(err, rst == 2 ? "no route to host" : "connection refused");
		state = T_CLOSED;
		return -1;
	}
	return 1;
}

/* up to n bytes. wait: 1/20 s at most */
int n_read(h, buf, n, wait)
int h, n, wait;
char *buf;
{
	long t = 0;
	int i, k;

	if (state == T_CLOSED)
		return -1;
	if (wait)
		t = s_ms();
	for (;;) {
		slip_poll();
		tcp_timer();
		if (rlen > 0) {
			k = rlen < n ? (int)rlen : n;
			for (i = 0; i < k; ++i)
				buf[i] = (char)rbuf[(rhead + i) % RBUF];
			rhead = (rhead + k) % RBUF;
			rlen -= k;
			/* the window had closed: say it is open again */
			if (state == T_EST && lastwin < MSS && rwin() >= MSS)
				tcp_seg(F_ACK, snd_nxt, (unsigned char *)0, 0);
			return k;
		}
		if (gotfin)
			return 0;
		if (state == T_DONE)
			return rst ? -1 : 0;
		if (!wait || since(t) >= 50)
			return -2;
		s_nap();
	}
}

int n_write(h, buf, n)
int h, n;
char *buf;
{
	int i, done = 0;
	long t = s_ms();

	while (done < n) {
		if (state != T_EST)
			return -1;
		for (i = 0; done < n && slen < SBUF; ++i)
			sbuf[slen++] = (unsigned char)buf[done++];
		tcp_output();
		if (done < n) {	/* the buffer is full: wait for acks */
			if (!slip_poll())
				s_nap();
			tcp_timer();
			if (since(t) > 60000L || ui_poll())
				return -1;
		}
	}
	return n;
}

/* After the server's FIN: our FIN, and done. Else (Esc, an error) a
 * reset: the server stops sending */
void n_close(h)
int h;
{
	if (state == T_EST) {
		if (gotfin)
			tcp_seg(F_FIN | F_ACK, snd_nxt, (unsigned char *)0, 0);
		else
			tcp_seg(F_RST | F_ACK, snd_nxt, (unsigned char *)0, 0);
	}
	state = T_CLOSED;
}

/* ---------- the serial port ---------- */

#ifdef __OS2__
/* OS/2 (Warp for the PowerPC): DosOpen COMn, the speed and the line
 * through the async IOCtls, reads with no wait, no flow control and no
 * XON/XOFF (SLIP is binary). */
#define INCL_DOS
#define INCL_DOSDEVIOCTL
#define INCL_DOSERRORS
#include <os2.h>

static HFILE com;

static int s_open(port, baud)
char *port;
long baud;
{
	ULONG act, pl, dl;
	USHORT b;
	LINECONTROL lc;
	DCBINFO dcb;
	RXQUEUE q;
	static UCHAR fl;

	if (DosOpen((PSZ)port, &com, &act, 0L, FILE_NORMAL, OPEN_ACTION_OPEN_IF_EXISTS,
		OPEN_FLAGS_FAIL_ON_ERROR | OPEN_SHARE_DENYREADWRITE |
		OPEN_ACCESS_READWRITE, (PEAOP2)0) != NO_ERROR)
		return -1;
	b = baud > 65535L ? 0 : (USHORT)baud;
	if (b) {
		pl = sizeof b;
		DosDevIOCtl(com, IOCTL_ASYNC, ASYNC_SETBAUDRATE, &b, pl, &pl,
			(PVOID)0, 0L, (PULONG)0);
	} else {		/* over 65535: the extended call */
		static struct { ULONG rate; UCHAR frac; } eb;

		eb.rate = (ULONG)baud;
		eb.frac = 0;
		pl = 5;
		DosDevIOCtl(com, IOCTL_ASYNC, ASYNC_EXTSETBAUDRATE, &eb, pl, &pl,
			(PVOID)0, 0L, (PULONG)0);
	}
	lc.bDataBits = 8;
	lc.bParity = 0;
	lc.bStopBits = 0;
	lc.fTransBreak = 0;
	pl = 3;
	DosDevIOCtl(com, IOCTL_ASYNC, ASYNC_SETLINECTRL, &lc, pl, &pl,
		(PVOID)0, 0L, (PULONG)0);
	dl = sizeof dcb;
	if (DosDevIOCtl(com, IOCTL_ASYNC, ASYNC_GETDCBINFO, (PVOID)0, 0L,
		(PULONG)0, &dcb, dl, &dl) == NO_ERROR) {
		dcb.fbCtlHndShake = MODE_DTR_CONTROL;	/* DTR on, no handshake */
		dcb.fbFlowReplace = MODE_RTS_CONTROL;	/* RTS on, no XON/XOFF */
		/* reads: no wait. Writes: 1/2 s at most (s_write puts no
		 * more than the queue has room for) */
		dcb.fbTimeout = (dcb.fbTimeout & ~(MODE_NO_WRITE_TIMEOUT |
			MODE_NOWAIT_READ_TIMEOUT)) | MODE_NOWAIT_READ_TIMEOUT;
		dcb.usWriteTimeout = 50;
		pl = sizeof dcb;
		DosDevIOCtl(com, IOCTL_ASYNC, ASYNC_SETDCBINFO, &dcb, pl, &pl,
			(PVOID)0, 0L, (PULONG)0);
	}
	pl = dl = 1;		/* what an earlier program left */
	DosDevIOCtl(com, IOCTL_GENERAL, DEV_FLUSHINPUT, &fl, pl, &pl, &fl, dl, &dl);
	pl = dl = 1;
	DosDevIOCtl(com, IOCTL_GENERAL, DEV_FLUSHOUTPUT, &fl, pl, &pl, &fl, dl, &dl);
	dl = sizeof q;
	if (DosDevIOCtl(com, IOCTL_ASYNC, ASYNC_GETINQUECOUNT, (PVOID)0, 0L,
		(PULONG)0, &q, dl, &dl) == NO_ERROR && q.cb > 0)
		s_queue = q.cb;
	return 0;
}

static int s_read(buf, n)
unsigned char *buf;
int n;
{
	ULONG got = 0;

	if (DosRead(com, buf, (ULONG)n, &got) != NO_ERROR)
		return 0;
	return (int)got;
}

static int s_write(buf, n)
unsigned char *buf;
int n;
{
	ULONG put = 0, dl;
	RXQUEUE q;

	/* no room in the driver's queue: the packet is lost, and TCP
	 * sends it again. The program never waits on the line */
	dl = sizeof q;
	if (DosDevIOCtl(com, IOCTL_ASYNC, ASYNC_GETOUTQUECOUNT, (PVOID)0, 0L,
		(PULONG)0, &q, dl, &dl) == NO_ERROR && q.cb > 0 &&
		(long)q.cb - (long)q.cch < (long)n)
		return 0;
	DosWrite(com, buf, (ULONG)n, &put);
	return (int)put;
}

static long s_ms()
{
	ULONG ms = 0;

	DosQuerySysInfo(QSV_MS_COUNT, QSV_MS_COUNT, &ms, sizeof ms);
	return (long)(ms & 0x3fffffffL);
}

static void s_nap()
{
	DosSleep(10L);
}
#endif /* __OS2__ */
