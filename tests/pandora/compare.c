/* The values of comparisons, of each type and condition */
#include "testio.h"

#define ALL(t, a, b) do { t x = a, y = b, *p = &y; \
	r = (x == y) + (x != y) * 2 + (x < y) * 4 + (x <= y) * 8 + (x > y) * 16 + (x >= y) * 32; \
	show(#t " " #a " " #b, r + ((x < *p) + (y >= x) * 2) * 100 + (!x) * 1000 + ((x == 5) + (x != 0) * 2 + (0 < y) * 4) * 10000); } while (0)
#define TYPE(t, name) static void name(void) { int r; ALL(t, 1, 2); ALL(t, 5, 5); ALL(t, 200, 3); ALL(t, 0, 0); ALL(t, -1, 1); ALL(t, 40000, -7); }
TYPE(int, t1) TYPE(unsigned, t2) TYPE(short, t3) TYPE(unsigned short, t4) TYPE(signed char, t5) TYPE(unsigned char, t6)
TYPE(long long, t7) TYPE(float, t8) TYPE(double, t9)

int f(int a, int b, int c, int d, int e, int g, int h)
{
	return (a < b) + (c < d) * 2 + ((e < g) == (g < h)) * 4 + ((a < b) + (b < c)) * ((c > d) + (d > e)) * 8;
}
unsigned char byte; short half; _Bool flag;

int main(void)
{
	int r, a[4] = { 3, 1, 2, 0 }, *p = a;

	t1(); t2(); t3(); t4(); t5(); t6(); t7(); t8(); t9();
	show("many", f(1, 2, 3, 4, 5, 6, 7)); show("many 2", f(7, 6, 5, 4, 3, 2, 1));
	show("pointers", (p == a) + (p < a + 1) * 2 + (p > a) * 4 + (p != 0) * 8);
	show("index", a[a[1] == 1] + a[(p[2] > p[1]) + 1] * 10);
	byte = p[0] > p[1]; half = p[0] < p[1]; flag = p[2] >= 2; show("stored", byte + half * 10 + flag * 100);
	r = 3; r = r == 3; show("same variable", r);
	r = 7; r += r > 3; r -= r < 3; show("added", r);
	show("argument", f(a[0] < 4, a[1] < 1, 3 > a[2], 0, 1, 2, a[3] == 0));
	show("tested", (a[0] == 3) ? (a[1] > a[0]) + 5 : 6);
	show("negated", !(a[0] > a[1]) + !!(a[0] > a[1]) * 10 + -(a[0] > a[1]) * 100 + ~(a[0] < a[1]));
	return 0;
}
