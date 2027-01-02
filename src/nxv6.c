/* nxv6.c - Archaic's network for xv6 (RISC-V) with microps, the TCP/IP of
 * pandax381/xv6-riscv-net: BSD-like sockets in the kernel, but no
 * select(), no resolver (WRP's address is a number, as 10.0.2.2) and at
 * most 2048 bytes in a recv() or send().
 *
 * waitio(fd, ticks) of the kernel in LEMU's kit waits for the socket, a
 * key or the mouse, at most some ticks (1/10 s, on x86-64 1/100 s):
 * xv6.c uses it too.
 *
 * The connect waits: a refused one ends at once, one with no answer
 * after 12 seconds. The window is not drawn meanwhile.
 */
#include "archaic.h"
#include "kernel/types.h"
#include "kernel/net/socket.h"

int socket(int, int, int);
int connect(int, struct sockaddr *, int);
int recv(int, char *, int);
int send(int, char *, int);
int close(int);
int waitio(int fd, int ticks);
int inet_pton(int family, const char *s, void *to);
uint16_t htons(uint16_t n);
#define WAIT_SOCK 1		/* kernel/gfx.h */
#define MAXIO 2048

int n_open(host, port, err)
char *host, *err;
int port;
{
	static struct sockaddr_in sa;
	int s;

	sa.sin_family = AF_INET;
	sa.sin_port = htons((uint16_t)port);
	if (inet_pton(AF_INET, host, &sa.sin_addr) < 0) {
		scopy(err, "unknown host (xv6 knows only numbers)", 60);
		return -1;
	}
	s = socket(AF_INET, SOCK_STREAM, 0);
	if (s < 0) {
		scopy(err, "no socket", 60);
		return -1;
	}
	if (connect(s, (struct sockaddr *)&sa, sizeof sa) < 0) {
		scopy(err, "no answer: is the network on?", 60);
		close(s);
		return -1;
	}
	return s;
}

/* wait 1: at most a tick, and less when a key or the mouse comes */
int n_read(h, buf, n, wait)
int h, n, wait;
char *buf;
{
	if (!(waitio(h, wait ? 1 : 0) & WAIT_SOCK))
		return -2;
	n = recv(h, buf, n > MAXIO ? MAXIO : n);
	return n < 0 ? -1 : n;
}

int n_write(h, buf, n)
int h, n;
char *buf;
{
	int k;

	while (n > 0) {
		k = send(h, buf, n > MAXIO ? MAXIO : n);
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
