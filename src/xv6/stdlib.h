/* stdlib.h - for Archaic on xv6: see stdio.h. malloc and free are xv6's */
#ifndef _STDLIB_H
#define _STDLIB_H
void *malloc(unsigned int n);
void free(void *p);
void exit(int status) __attribute__((noreturn));
int atoi(const char *s);
char *getenv(const char *name);
int system(const char *cmd);
#endif
