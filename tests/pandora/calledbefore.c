/* Static functions that are called before PCC can know that they are static */
#include "testio.h"

#ifndef __PCC__		/* others want these to be declared */
static int undeclared(int), undeclaredinline(int), keeps(int), nested(int), called(int), largeone(int), inside(int);
static int declared(int);
#define	INSIDE
#else
extern int declared(int);
#define	INSIDE	extern int inside(int);
#endif

int fourth(int x) { return keeps(x) + 1; }
int first(int x) { return undeclared(x) + declared(x) * 100 + undeclaredinline(x) * 10000; }
static int caller(int x) { return called(x) + 1; }
int (*pointer(void))(int) { return declared; }
int third(int x) { INSIDE return inside(x); }
int second(int x) { return nested(x) + largeone(x); }

static int undeclared(int x) { return x * 2; }
static int declared(int x) { return x * 3; }
static inline int undeclaredinline(int x) { return x * 4; }
static int inside(int x) { return x * 7; }
static int called(int x) { return x * 5; }
static int keeps(int x) { static int n = 4; n += x; return n * 2; }
static int nested(int x) { return undeclared(x) + caller(x); }
static int largeone(int x)
{
	int i, sum = 0;

	for (i = 0; i < x; i++) {
		if (i % 2)
			sum += i * x;
		else
			sum -= i + x;
		sum ^= i << 3;
	}
	return sum;
}

int main(void)
{
	show("first", first(7));
	show("second", second(9));
	show("third", third(6));
	show("fourth", fourth(6) * 1000);
	show("fourth", fourth(7));
	show("caller", caller(3));
	show("pointer", pointer()(4));
	show("after", undeclared(5) + declared(6));
	return 0;
}
