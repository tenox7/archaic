#ifndef _STDLIB_H
#define _STDLIB_H
char *malloc(unsigned n);
char *calloc(unsigned n, unsigned size);
void free(char *p);
char *getenv(char *s);
void exit(int n);
int atoi(char *s);
#endif
