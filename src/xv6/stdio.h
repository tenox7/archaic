/* stdio.h - for Archaic on xv6: only what Archaic uses. The code is in
 * xv6lib.c. The guard is not _STDIO_H: with that one, xv6's
 * kernel/types.h leaves out its types. */
#ifndef _XV6_STDIO_H
#define _XV6_STDIO_H
#define NULL ((void*)0)
#define EOF (-1)
typedef struct _file {
	int fd;
	int pos, len;		/* place in buf, bytes in it */
	int mode;		/* 1 read, 2 write */
	unsigned char buf[512];
} FILE;
extern FILE _iobs[];
#define stdin (&_iobs[0])
#define stdout (&_iobs[1])
#define stderr (&_iobs[2])
int printf(const char *f, ...) __attribute__((format(printf, 1, 2)));
int fprintf(FILE *fp, const char *f, ...) __attribute__((format(printf, 2, 3)));
int sprintf(char *s, const char *f, ...) __attribute__((format(printf, 2, 3)));
FILE *fopen(const char *name, const char *mode);
int fclose(FILE *fp);
int fflush(FILE *fp);
unsigned long fwrite(const void *p, unsigned long size, unsigned long n, FILE *fp);
int putc(int c, FILE *fp);
int getc(FILE *fp);
int fputs(const char *s, FILE *fp);
#endif
