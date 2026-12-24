/* The same code for both compilers. Each half calls the other's functions.
 * MINE and THEIRS paste a prefix; the old compiler has no ## operator, so the names are spelt out. */
#include "abi.h"
#ifdef PCCHALF
#define OUTINT pccint
#define OUTDBL pccdbl
#define OUTFLT pccflt
#define OUTPAIR pccpair
#define OUTSTR pccstr
#define OUTBLK pccblk
#define OUTMIX pccmix
#define OUTTINY pcctiny
#define OUTGLOB pccglob
#define OUTTEST pcctest
#define ININT accint
#define INDBL accdbl
#define INFLT accflt
#define INPAIR accpair
#define INSTR accstr
#define INBLK accblk
#define INMIX accmix
#define INTINY acctiny
#define INGLOB accglob
#define WHO "pcc calls cc"
#else
#define OUTINT accint
#define OUTDBL accdbl
#define OUTFLT accflt
#define OUTPAIR accpair
#define OUTSTR accstr
#define OUTBLK accblk
#define OUTMIX accmix
#define OUTTINY acctiny
#define OUTGLOB accglob
#define OUTTEST acctest
#define ININT pccint
#define INDBL pccdbl
#define INFLT pccflt
#define INPAIR pccpair
#define INSTR pccstr
#define INBLK pccblk
#define INMIX pccmix
#define INTINY pcctiny
#define INGLOB pccglob
#define WHO "cc calls pcc"
#endif
int printf();
int OUTGLOB = 1234;
extern int INGLOB;

int OUTINT(c, s, i, u) char c; short s; int i; unsigned u; { return c * 1000000 + s * 1000 + i * 10 + u; }
double OUTDBL(a, i, b) double a; int i; double b; { return a * i - b; }
double OUTFLT(a, b) float a, b; { return a / b; }
struct pair OUTPAIR(p, k) struct pair p; int k; { struct pair q; q.x = p.y + k; q.y = p.x - k; return q; }
int OUTSTR(before, t, r, p, after) int before; struct tiny t; struct three r; struct pair p; int after; { return before * 10000 + t.c * 1000 + (r.c[0] + r.c[1] * 2 + r.c[2] * 3) * 10 + p.x + p.y * 3 + after; }
struct block OUTBLK(k) int k; { struct block b; int i; for (i = 0; i < 12; i++) b.a[i] = i * k; return b; }
double OUTMIX(m, i) struct mixed m; int i; { return m.s + m.d * i + m.c; }
struct tiny OUTTINY(c) int c; { struct tiny t; t.c = c; return t; }

extern int ININT(), INSTR(); extern double INDBL(), INFLT(), INMIX();
extern struct pair INPAIR(); extern struct block INBLK(); extern struct tiny INTINY();

int OUTTEST()
{
	struct pair p, q; struct tiny t; struct three r; struct mixed m; struct block b; int i, n; int (*fp)(); register int k; register char *s;

	k = 77; s = "kept";
	printf("%s\n", WHO);
	printf("int %d\n", ININT('A', -5, 7, 3));
	i = (int)(INDBL(2.5, 4, 0.5) * 100.0); printf("dbl %d\n", i);
	i = (int)(INFLT(7.0, 2.0) * 100.0); printf("flt %d\n", i);
	p.x = 10; p.y = 20; q = INPAIR(p, 3); printf("pair %d %d\n", q.x, q.y);
	t.c = 2; r.c[0] = 1; r.c[1] = 2; r.c[2] = 3; printf("str %d\n", INSTR(4, t, r, p, 5));
	b = INBLK(3); for (i = n = 0; i < 12; i++) n = n + b.a[i]; printf("blk %d\n", n);
	m.s = -3; m.d = 1.25; m.c = 9; i = (int)(INMIX(m, 4) * 100.0); printf("mix %d\n", i);
	t = INTINY(66); printf("tiny %c\n", t.c);
	fp = ININT; printf("ptr %d\n", (*fp)(1, 2, 3, 4)); printf("glob %d %d %s\n", INGLOB, k, s);
	printf("size %d %d %d\n", sizeof(struct tiny), sizeof(struct three), sizeof(struct mixed));
	return 0;
}
