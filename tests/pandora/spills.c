/* Sums with scaled indexes in expressions that need more registers than there are */
#include "testio.h"

int table[40], one = 1;
int id(int x) { return x; }

int main(void)
{
	int a = one, b = one + 1, c = one + 2, d = one + 3, e = one + 4, f = one + 5, *p = table + 2, i;

	for (i = 0; i < 40; i++)
		table[i] = i * i;
	for (i = 0; i < 4; i++, a += 2, b++, c--, d += 3) {
		show("sum", (a + b * 4) * (c + d * 8) + (e + f * 2) * ((b + c * 4) - (a + e * 8) * (d + b * 2)));
		show("calls", a + id(b) * 4 + (c + id(d) * 8) * (id(e) + (f + id(a) * 2) * (b + id(c) * 4)));
		show("mixed", (a == id(b)) + (c < id(d)) * 2 + (e > id(f)) * 4 + ((a + id(1) * 8) * 100 + (b != id(b)) * 1000) * 3);
		show("pointers", (p + a)[id(b)] + *(p + id(c) + b) - (&p[id(d)] - &p[a + id(b)]) * (p[b] + d * 4));
		show("addresses", (int)(&table[id(a)] - &table[id(b) + a * 2]) + ((char *)&table[a + id(b)] - (char *)table));
	}
	return 0;
}
