/* Initialised structures with bit-fields and a flexible array member (from panos-mp, in MicroPython's qstr pools) */
#include "testio.h"

struct s { unsigned a : 31; unsigned b : 1; int c[]; };
struct t { unsigned a : 8; char c[]; };
struct s s1 = { 0, 1, { 7 } };
struct s s2 = { 2, 1, { 3, 4, 5 } };
struct s s3 = { 9, 1 };
struct s s4 = { 6, 0, { 8 } };
struct t t1 = { 1, "abcd" };
struct t t2 = { 2, "e" };
struct t t3 = { 3, { 'f', 'g' } };
struct { unsigned a : 3, b : 7; } last = { 5, 99 };

int main(void)
{
	static struct s inner = { 11, 1, { 12, 13 } };
	static struct s inner2 = { 14, 1, { 15 } };

	show("s1", s1.a * 1000 + s1.b * 100 + s1.c[0]);
	show("s2", s2.a * 1000 + s2.b * 100 + s2.c[0] + s2.c[2] * 10000);
	show("s3", s3.a * 1000 + s3.b * 100);
	show("s4", s4.a * 1000 + s4.b * 100 + s4.c[0]);
	show("t1", t1.a * 1000 + t1.c[0] + t1.c[3]);
	show("t2", t2.a * 1000 + t2.c[0] + t2.c[1]);
	show("t3", t3.a * 1000 + t3.c[0] + t3.c[1]);
	show("last", last.a * 1000 + last.b);
	show("inner", inner.a * 1000 + inner.b * 100 + inner.c[1]);
	show("inner2", inner2.a * 1000 + inner2.b * 100 + inner2.c[0]);
	return 0;
}
