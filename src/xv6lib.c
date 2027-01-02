/* xv6lib.c - the small part of a C library that Archaic needs on xv6
 * (RISC-V and x86-64). xv6's own one (ulib.c, umalloc.c) has the system calls,
 * malloc() and atoi(), but no files with a buffer, no sprintf() and no
 * clock. The names of xv6's printf() clash with these: mkxv6 links
 * without its printf.o.
 *
 * The clock on RISC-V is the CPU's time counter (rdtime, 10 MHz in QEMU's
 * virt machine). xv6's kernel must allow it for programs (scounteren: the
 * kernel of LEMU's kit does). On x86-64 it is uptime(), 100 ticks a second.
 */
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <stdarg.h>

int read(int fd, void *p, int n);
int write(int fd, const void *p, int n);
int open(const char *name, int mode);
int close(int fd);
#define O_RDONLY 0		/* kernel/fcntl.h */
#define O_WRONLY 1
#define O_CREATE 0x200
#ifdef __x86_64__
#define O_TRUNC 0		/* it has none: fopen() deletes the file */
int unlink(const char *name);
int uptime(void);
#else
#define O_TRUNC 0x400
#endif

FILE _iobs[3] = { { 0, 0, 0, 1, { 0 } }, { 1, 0, 0, 2, { 0 } }, { 2, 0, 0, 2, { 0 } } };

/* xv6 gives a program a stack of one page: too small. The program starts
 * here (mkxv6), takes its own one and goes on with start() in ulib.c.
 * x86-64's xv6 has no start(): main() and exit() */
char xv6_stack[65536] __attribute__((aligned(16)));
#ifdef __x86_64__
__asm__(".globl xv6_start\n"
	"xv6_start: lea xv6_stack + 65536(%rip), %rsp\n"
	"	call main\n"
	"	call exit\n");

long xv6_ms()
{
	return uptime() * 10L;
}
#else
__asm__(".globl xv6_start\n"
	"xv6_start: la sp, xv6_stack + 65536\n"
	"	j start\n");

long xv6_ms()
{
	unsigned long t;

	__asm__ volatile("rdtime %0" : "=r"(t));
	return (long)(t / 10000);
}
#endif

time_t time(time_t *t)
{
	long s = xv6_ms() / 1000;

	if (t)
		*t = s;
	return s;
}

char *getenv(const char *name)	/* xv6 has no environment */
{
	(void)name;
	return 0;
}

FILE *fopen(const char *name, const char *mode)
{
	FILE *fp;
	int fd;

#ifdef __x86_64__
	if (*mode == 'w')
		unlink(name);
#endif
	fd = open(name, *mode == 'r' ? O_RDONLY : O_WRONLY | O_CREATE | O_TRUNC);

	if (fd < 0)
		return 0;
	fp = malloc(sizeof *fp);
	if (!fp) {
		close(fd);
		return 0;
	}
	fp->fd = fd;
	fp->pos = fp->len = 0;
	fp->mode = *mode == 'r' ? 1 : 2;
	return fp;
}

int fflush(FILE *fp)
{
	int n = fp->len;

	if (fp->mode != 2 || n == 0)
		return 0;
	fp->len = 0;
	return write(fp->fd, fp->buf, n) == n ? 0 : EOF;
}

int fclose(FILE *fp)
{
	int r = fflush(fp);

	close(fp->fd);
	if (fp < _iobs || fp >= _iobs + 3)
		free(fp);
	return r;
}

int putc(int c, FILE *fp)
{
	fp->buf[fp->len++] = c;
	if ((fp->len == (int)sizeof fp->buf || (c == '\n' && fp->fd <= 2)) &&
		fflush(fp) < 0)
		return EOF;
	return c & 0377;
}

int getc(FILE *fp)
{
	if (fp->pos >= fp->len) {
		fp->pos = 0;
		fp->len = read(fp->fd, fp->buf, sizeof fp->buf);
		if (fp->len <= 0) {
			fp->len = 0;
			return EOF;
		}
	}
	return fp->buf[fp->pos++];
}

int fputs(const char *s, FILE *fp)
{
	while (*s)
		if (putc(*s++, fp) == EOF)
			return EOF;
	return 0;
}

unsigned long fwrite(const void *p, unsigned long size, unsigned long n, FILE *fp)
{
	const unsigned char *s = p;
	unsigned long i;

	for (i = 0; i < size * n; ++i)
		if (putc(s[i], fp) == EOF)
			return i / size;
	return n;
}

/* the formats of Archaic: %d %u %x %ld %lu %lx %c %s %%, with -, 0, a
 * width and a precision. Into s, or to fp if s is 0 */
static int fmt(char *s, FILE *fp, const char *f, va_list ap)
{
	static const char hex[] = "0123456789abcdef";
	char t[24], *p;
	int n = 0, left, zero, w, prec, lng, neg, k, c;
	unsigned long u;
	long v;

#define OUT(ch) (s ? (void)(s[n] = (ch)) : (void)putc((ch), fp), ++n)
	for (; *f; ++f) {
		if (*f != '%') {
			OUT(*f);
			continue;
		}
		left = zero = w = lng = neg = 0;
		prec = -1;
		for (++f; *f == '-' || *f == '0'; ++f)
			if (*f == '-')
				left = 1;
			else
				zero = 1;
		for (; *f >= '0' && *f <= '9'; ++f)
			w = w * 10 + *f - '0';
		if (*f == '.')
			for (prec = 0, ++f; *f >= '0' && *f <= '9'; ++f)
				prec = prec * 10 + *f - '0';
		while (*f == 'l') {
			lng = 1;
			++f;
		}
		p = t + sizeof t;
		switch (c = *f) {
		case 0:
			--f;
			continue;
		case 'd':
			v = lng ? va_arg(ap, long) : va_arg(ap, int);
			neg = v < 0;
			u = neg ? -(unsigned long)v : (unsigned long)v;
			break;
		case 'u':
		case 'x':
			u = lng ? va_arg(ap, unsigned long) : va_arg(ap, unsigned int);
			break;
		case 's':
			p = va_arg(ap, char *);
			if (!p)
				p = "(null)";
			for (k = 0; p[k] && (prec < 0 || k < prec); ++k)
				;
			goto put;
		case 'c':
			*--p = va_arg(ap, int);
			k = 1;
			goto put;
		default:
			OUT(c);
			continue;
		}
		do
			*--p = hex[u % (c == 'x' ? 16 : 10)];
		while ((u /= c == 'x' ? 16 : 10) != 0);
		while (t + sizeof t - p < prec && p > t + 1)
			*--p = '0';
		if (neg && zero && !left) {
			OUT('-');
			--w;
		} else if (neg)
			*--p = '-';
		k = (int)(t + sizeof t - p);
		for (; zero && !left && w > k; --w)
			OUT('0');
	put:
		for (; !left && w > k; --w)
			OUT(' ');
		for (w -= k; k > 0; --k)
			OUT(*p++);
		for (; w > 0; --w)
			OUT(' ');
	}
	if (s)
		s[n] = 0;
	return n;
}

int sprintf(char *s, const char *f, ...)
{
	va_list ap;
	int n;

	va_start(ap, f);
	n = fmt(s, (FILE *)0, f, ap);
	va_end(ap);
	return n;
}

int fprintf(FILE *fp, const char *f, ...)
{
	va_list ap;
	int n;

	va_start(ap, f);
	n = fmt((char *)0, fp, f, ap);
	va_end(ap);
	return n;
}

int printf(const char *f, ...)
{
	va_list ap;
	int n;

	va_start(ap, f);
	n = fmt((char *)0, stdout, f, ap);
	va_end(ap);
	return n;
}
