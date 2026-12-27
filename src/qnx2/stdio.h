/* stdio.h - for Archaic on QNX 2 (C86 Plus): only what Archaic and
 * qwl.lib use. The code is in qnxlib.c. */
#ifndef _STDIO_H
#define _STDIO_H
#ifndef NULL
#define NULL 0L
#endif
#define EOF (-1)
typedef unsigned int size_t;
typedef struct _file {
	int fd;			/* -1: closed */
	int pos, len;		/* place in buf, bytes in it (reading) */
	int mode;		/* 1 read, 2 write */
	int eof;
	unsigned char *buf;
} FILE;
extern FILE _iobs[];
#define stdin (&_iobs[0])
#define stdout (&_iobs[1])
#define stderr (&_iobs[2])
int printf(char *f, ...);
int fprintf(FILE *fp, char *f, ...);
int sprintf(char *s, char *f, ...);
FILE *fopen(char *name, char *mode);
int fclose(FILE *fp);
int fflush(FILE *fp);
int fwrite(char *p, int size, int n, FILE *fp);
int fputc(int c, FILE *fp);
#define putc(c, fp) fputc(c, fp)
int fgetc(FILE *fp);
#define getc(fp) fgetc(fp)
int fputs(char *s, FILE *fp);
int remove(char *name);
int fget(char *p, unsigned n, FILE *fp);
int fput(char *p, unsigned n, FILE *fp);
int fseek(FILE *fp, long off, int from);
#endif
