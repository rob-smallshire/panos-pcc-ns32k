/* The conditional operator converts its operands like any arithmetic operator */
#include "testio.h"

signed char s = -3; unsigned char u = 200; short h = -4; unsigned short w = 65000; _Bool yes = 1, no;
int f(int p) { return p ? s : u; }
int g(int p) { return p ? h : w; }
int k(int p) { return p ? s : w; }
int b(int p) { return p ? yes : no; }

int main(void)
{
	int p;

	for (p = 0; p < 2; p++) {
		show("schar uchar", f(p)); show("short ushort", g(p)); show("schar ushort", k(p)); show("bool", b(p));
	}
	show("size", sizeof(p ? s : u) * 1000 + sizeof(p ? s : s) * 100 + sizeof(p ? h : w));
	show("negative", (p ? s : u) < 0);
	return 0;
}
