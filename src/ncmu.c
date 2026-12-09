/* ncmu.c - Archaic's network for CMU-OpenVMS/IP (CMU-Tek TCP/IP) on
 * VMS 4: $QIO to its IP device, the logical name INET$DEVICE. Built on
 * MicroVMS 4.7 with VAX C 2.4 and CMU-OpenVMS/IP 6.3 (mkvws.com, CMUIP).
 *
 * The device's calls (IPDRIVER, CMU's driver):
 * - IO$_CREATE opens: P1 the host's name (ASCIZ, 20 bytes at most with
 *   the 0; the ACP reads 10.0.2.2 as an address), P2 the port, P3 0 (any
 *   local port), P4 1 (active open), P5 0 (TCP), P6 the time-out in
 *   seconds.
 * - IO$_READVBLK reads (P1 buffer, P2 size): it ends when data comes.
 * - IO$_WRITEVBLK sends (P1, P2, P3 bit 0: push). 8192 bytes at most.
 * - IO$_DELETE closes (P1 0: a normal close).
 * - The I/O status block: the status, the bytes, then CMU's error when
 *   the status is SS$_ABORT.
 * n_read keeps one read going on each connection, with an event flag,
 * and looks at its status block. To wait 1/20 s it waits for that flag
 * or a timer's ($SETIMR, $WFLOR). The display (uis.c) has no file: its
 * input waits until n_read returns (as with nsock.c's UCX).
 */
#include "archaic.h"
#include <descrip.h>
#include <iodef.h>
#include <ssdef.h>

#define NC 4			/* connections */
#define RBUF 4096		/* a read */
#define CWAIT 20		/* seconds to wait for a connect */
#define TMO 60			/* the ACP's time-out: seconds */

static $DESCRIPTOR(dev, "INET$DEVICE");
static unsigned short chan[NC];
static int used[NC];
static int busy[NC];		/* a read goes on */
static unsigned short iosb[NC][4];
static char rbuf[NC][RBUF];
static int have[NC], at[NC];	/* bytes in rbuf, the next one */
static int ended[NC];
static unsigned long ef[NC], tef;	/* event flags */
static int efok;
static long tick[2] = { -500000L, -1L };	/* 1/20 s, in 100 ns */
static char hbuf[20];

int sys$assign(), sys$dassgn(), sys$qio(), sys$qiow(), sys$setimr(),
	sys$wflor(), sys$cantim(), sys$cancel(), sys$clref(), lib$get_ef();

static int getefs()
{
	int i;

	if (efok)
		return 0;
	if (!(lib$get_ef(&tef) & 1))
		return -1;
	for (i = 0; i < NC; ++i)
		if (!(lib$get_ef(&ef[i]) & 1))
			return -1;
	efok = 1;
	return 0;
}

/* wait for flag f or 1/20 s */
static void fwait(f)
unsigned long f;
{
	unsigned long m;

	if (sys$setimr(tef, tick, 0, 1) & 1) {
		m = (1L << (f & 31)) | (1L << (tef & 31));
		sys$wflor(f, m);
		sys$cantim(1, 0);
	}
}

int n_open(host, port, err)
char *host, *err;
int port;
{
	int h, i;
	long t0;

	if (getefs() < 0) {
		scopy(err, "no event flag", 60);
		return -1;
	}
	for (h = 0; h < NC && used[h]; ++h)
		;
	if (h == NC) {
		scopy(err, "no connection free", 60);
		return -1;
	}
	for (i = 0; host[i] && i < (int)sizeof hbuf - 1; ++i)
		hbuf[i] = host[i];
	if (host[i]) {
		scopy(err, "host name too long", 60);
		return -1;
	}
	hbuf[i] = 0;
	if (!(sys$assign(&dev, &chan[h], 0, 0) & 1)) {
		scopy(err, "no TCP/IP (INET$DEVICE)", 60);
		return -1;
	}
	iosb[h][0] = 0;
	if (!(sys$qio(ef[h], chan[h], IO$_CREATE, iosb[h], 0, 0,
		hbuf, port, 0, 1, 0, TMO) & 1)) {
		sys$dassgn(chan[h]);
		scopy(err, "can't open", 60);
		return -1;
	}
	t0 = now();
	while (iosb[h][0] == 0) {
		fwait(ef[h]);
		if (iosb[h][0])
			break;
		if (ui_poll() || now() - t0 >= CWAIT) {
			scopy(err, now() - t0 >= CWAIT ? "no answer" :
				"stopped", 60);
			sys$cancel(chan[h]);
			sys$dassgn(chan[h]);
			return -1;
		}
	}
	if (iosb[h][0] != SS$_NORMAL) {
		if (iosb[h][0] == SS$_ABORT)
			sprintf(err, "error %x", (int)(iosb[h][2] |
				((long)iosb[h][3] << 16)));
		else
			sprintf(err, "error %d", (int)iosb[h][0]);
		sys$dassgn(chan[h]);
		return -1;
	}
	used[h] = 1;
	busy[h] = 0;
	have[h] = at[h] = 0;
	ended[h] = 0;
	return h;
}

/* start a read, if none goes on */
static void rstart(h)
int h;
{
	if (busy[h] || ended[h])
		return;
	iosb[h][0] = 0;
	if (sys$qio(ef[h], chan[h], IO$_READVBLK, iosb[h], 0, 0,
		rbuf[h], RBUF, 0, 0, 0, 0) & 1)
		busy[h] = 1;
	else
		ended[h] = 1;
}

/* the read that went on has ended: its bytes, or the end */
static void rdone(h)
int h;
{
	busy[h] = 0;
	if (iosb[h][0] == SS$_NORMAL && iosb[h][1] > 0) {
		have[h] = iosb[h][1];
		at[h] = 0;
	} else
		ended[h] = 1;
}

int n_read(h, buf, n, wait)
int h, n, wait;
char *buf;
{
	int k;

	if (h < 0 || h >= NC || !used[h])
		return -1;
	if (at[h] >= have[h]) {
		rstart(h);
		if (busy[h] && iosb[h][0] == 0 && wait)
			fwait(ef[h]);
		if (busy[h] && iosb[h][0] != 0)
			rdone(h);
		if (at[h] >= have[h])
			return ended[h] ? 0 : -2;
	}
	k = have[h] - at[h];
	if (k > n)
		k = n;
	for (n = 0; n < k; ++n)
		buf[n] = rbuf[h][at[h] + n];
	at[h] += k;
	return k;
}

int n_write(h, buf, n)
int h, n;
char *buf;
{
	static unsigned short wsb[4];
	int k;

	if (h < 0 || h >= NC || !used[h])
		return -1;
	while (n > 0) {
		k = n > 8192 ? 8192 : n;
		if (!(sys$qiow(0, chan[h], IO$_WRITEVBLK, wsb, 0, 0,
			buf, k, 1, 0, 0, 0) & 1) || wsb[0] != SS$_NORMAL)
			return -1;
		buf += k;
		n -= k;
	}
	return 0;
}

void n_close(h)
int h;
{
	static unsigned short csb[4];

	if (h < 0 || h >= NC || !used[h])
		return;
	if (busy[h])
		sys$cancel(chan[h]);
	sys$qiow(0, chan[h], IO$_DELETE, csb, 0, 0, 0, 0, 0, 0, 0, 0);
	sys$dassgn(chan[h]);
	used[h] = 0;
	busy[h] = 0;
}
