/* Conversion to _Bool, whose code has jumps, inside other expressions */
#include "testio.h"

static int calls;
static int count(int x) { calls++; return x; }
static _Bool nonzero(int x) { return x; }
static _Bool equal(int x, int y) { return x == y; }
static _Bool real(double x) { return x; }
static _Bool below(double x) { return x < 0.5; }
static _Bool pointer(void *p) { return p; }
static _Bool inverse(int x) { return !x; }
static _Bool both(int x, int y) { return x && y; }

int main(void)
{
	int no = 0, yes = 4, i;
	unsigned char u = 256 - 1;
	_Bool b, array[3] = { 7, 0, 256 };

	show("functions", nonzero(256) + equal(3, 3) * 2 + real(0.25) * 4 + below(0.25) * 8 + pointer(&no) * 16 + inverse(0) * 32 + both(yes, 256) * 64);
	show("zeros", nonzero(0) + equal(3, 4) + real(0) + below(1) + pointer(0) + inverse(9) + both(yes, no));
	show("and", no && (_Bool)count(5)); show("calls", calls);
	show("or", yes || (_Bool)count(5)); show("calls", calls);
	show("conditional", no ? (_Bool)count(5) : 3); show("calls", calls);
	show("called", (yes && (_Bool)count(5)) + (no || (_Bool)count(0)) * 10); show("calls", calls);
	show("logical and", no && (_Bool)(count(5) == 5)); show("calls", calls);
	show("sum", (_Bool)yes + (_Bool)(yes == 4) * 10 + (_Bool)no * 100 + (_Bool)!no * 1000);
	i = 3; b = i++; show("side effect", b * 10 + i);
	i = 3; b = i++ == 3; show("side effect of a comparison", b * 10 + i);
	i = 0; b = (i = 5, i > 4); show("comma", b * 10 + i);
	b = yes; b = b == no; show("assigned", b);
	b = u; b += 3; show("added", b); b--; show("less", b); b = !b; show("not", b);
	show("array", array[0] + array[1] * 10 + array[2] * 100);
	array[(_Bool)yes] = u > 5; show("element", array[1]);
	for (i = 0; (_Bool)(i < 5); i++) ;
	show("loop", i);
	show("argument", nonzero((_Bool)yes) + count((_Bool)(yes > no)));
	return 0;
}
