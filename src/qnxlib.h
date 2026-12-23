/* qnxlib.h - the kernel of QNX 2 for Archaic (qnx0.asm, qnxlib.c) */
typedef struct mx {		/* a part of a message */
	char *p;
	unsigned zero;
	unsigned len;
} Mx;
#define MX(m, a, n) ((m).p = (char *)(a), (m).zero = 0, (m).len = (n))
unsigned sendm(unsigned tid, unsigned ns, unsigned nr, Mx *s, Mx *r);
unsigned send(unsigned tid, char *s, char *r, unsigned ns, unsigned nr);
unsigned receive(unsigned tid, char *m, unsigned n);
unsigned creceive(unsigned tid, char *m, unsigned n);
unsigned vc_create(unsigned nid, unsigned tid, unsigned size);
int vc_release(unsigned vid);
unsigned name_locate(char *name, unsigned nid, unsigned size);
unsigned task_info(unsigned tid, unsigned what);
unsigned detach(unsigned port);
unsigned attach(unsigned port);
int set_exception(unsigned tid, unsigned lo, unsigned hi);
/* magic memory (qnx0.asm) */
extern unsigned Exc_allow[2], Exc_pending[2], Exc_permit[2];
extern unsigned Exit_status, My_tid, My_nid, My_cd_nid;
extern unsigned My_tty_nid;
extern unsigned char My_tty, Cmd_flags;
extern unsigned Data_selector;
int delay(unsigned ticks);	/* wait, 1/20 s each */
char *memcpy(char *d, char *s, unsigned n);
char *memset(char *d, int c, unsigned n);
unsigned strlen(char *s);
char *strcpy(char *d, char *s);
char *strncpy(char *d, char *s, unsigned n);
char *strcat(char *d, char *s);
char *strchr(char *s, int c);
int strcmp(char *a, char *b);
long strtol(char *s, char **end, int base);
int vsprintf(char *s, char *f, char *ap);
