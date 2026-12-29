/* nminix.c - Archaic's network for Minix 2.0 (its own TCP/IP, the server
 * inet): /dev/tcp and ioctls, no sockets.
 *
 * Minix has no select(). A read with O_NONBLOCK says EAGAIN when nothing
 * is there, and mgr.c's mgr_wait() then waits a short time, for a key or
 * the mouse. With no window (-t, -u) a read waits.
 *
 * The connect waits, at most CWAIT seconds (alarm): O_NONBLOCK would end it
 * at once. The window is not drawn meanwhile.
 *
 * inet gives a program its bytes when the read is full, or when the other
 * side set PSH in the segment. LEMU's and Hatari's SLIP set it in all of
 * them; most systems set it only at the end of a write.
 */
#include "archaic.h"
#include <sys/types.h>
#include <sys/ioctl.h>
#include <net/hton.h>
#include <net/netlib.h>
#include <net/gen/in.h>
#include <net/gen/inet.h>
#include <net/gen/tcp.h>
#include <net/gen/tcp_io.h>
#include <net/gen/netdb.h>
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <unistd.h>

#define CWAIT 20		/* seconds to wait for a connect */

int mgr_wait P((long ms));	/* mgr.c */

static int nb;			/* the connection is O_NONBLOCK now */

static void nbio(h, on)
int h, on;
{
	if (on != nb)
		fcntl(h, F_SETFL, on ? O_NONBLOCK : 0);
	nb = on;
}

static void onalrm(sig)
int sig;
{
}

int n_open(host, port, err)
char *host, *err;
int port;
{
	static nwio_tcpconf_t tc;
	static nwio_tcpcl_t cl;
	static struct sigaction sa;
	struct hostent *he;
	ipaddr_t ip;
	int h, e, i;
	char *p, *d;

	ip = inet_addr(host);
	if (ip == (ipaddr_t)-1) {
		he = gethostbyname(host);
		if (!he) {
			scopy(err, "unknown host", 60);
			return -1;
		}
		p = he->h_addr;
		d = (char *)&ip;
		for (i = 0; i < (int)sizeof ip; ++i)
			d[i] = p[i];
	}
	h = open(TCP_DEVICE, O_RDWR);
	if (h < 0) {
		scopy(err, "no /dev/tcp: is the network on?", 60);
		return -1;
	}
	nb = 0;
	tc.nwtc_flags = NWTC_LP_SEL | NWTC_SET_RA | NWTC_SET_RP;
	tc.nwtc_remaddr = ip;
	tc.nwtc_remport = htons((tcpport_t)port);
	cl.nwtcl_flags = 0;
	cl.nwtcl_ttl = 0;
	e = 0;
	if (ioctl(h, NWIOSTCPCONF, &tc) < 0)
		e = errno;
	else {
		sa.sa_handler = onalrm;		/* no SA_RESTART on Minix */
		sigaction(SIGALRM, &sa, (struct sigaction *)0);
		alarm(CWAIT);
		if (ioctl(h, NWIOTCPCONN, &cl) < 0)
			e = errno;
		alarm(0);
	}
	if (e == 0)
		return h;
	close(h);
	if (e == EINTR || e == ETIMEDOUT)
		scopy(err, "no answer", 60);
	else if (e == ECONNREFUSED)
		scopy(err, "connection refused", 60);
	else
		sprintf(err, "error %d", e);
	return -1;
}

int n_read(h, buf, n, wait)
int h, n, wait;
char *buf;
{
	static int idle;		/* reads in a row that got nothing */
	int k;

	nbio(h, g_fd() >= 0 || !wait);
	k = read(h, buf, n);
	if (k < 0 && errno == EAGAIN && wait) {
		if (idle < 20)
			++idle;
		mgr_wait(idle < 20 ? 50L : 250L);	/* a key ends it at once */
		k = read(h, buf, n);
	}
	if (k > 0)
		idle = 0;
	if (k < 0)
		return errno == EAGAIN || errno == EINTR ? -2 : -1;
	return k;
}

int n_write(h, buf, n)
int h, n;
char *buf;
{
	int k;

	nbio(h, 0);
	while (n > 0) {
		k = write(h, buf, n);
		if (k <= 0)
			return -1;
		buf += k;
		n -= k;
	}
	return 0;
}

void n_close(h)
int h;
{
	close(h);
}
