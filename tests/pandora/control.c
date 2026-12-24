/* Control flow, recursion, switches and strings */
#include "testio.h"

static int fib(int n) { return n < 2 ? n : fib(n-1) + fib(n-2); }
static int ack(int m, int n) { return m == 0 ? n+1 : n == 0 ? ack(m-1, 1) : ack(m-1, ack(m, n-1)); }
static int dense(int x)
{
	switch (x) {
	case 0: return 10; case 1: return 21; case 2: x += 5; case 3: return x;
	case 4: case 5: return -1; case 6: return 60; case 7: return 71; case 8: return 82;
	case 9: return 93; case 10: break; default: return 1000 + x;
	}
	return 5;
}
static int sparse(int x)
{
	switch (x) {
	case -2000000000: return 1; case -5: return 2; case 0: return 3; case 77: return 4;
	case 1000: return 5; case 65536: return 6; case 2000000000: return 7;
	}
	return 0;
}
static int uswitch(unsigned x) { switch (x) { case 0x80000000u: return 1; case 5: return 2; case 0xffffffffu: return 3; } return 4; }
static int side; static int bump(int r) { side++; return r; }
static int vowels(const char *s) { int n = 0; for (; *s; s++) switch (*s) { case 'a': case 'e': case 'i': case 'o': case 'u': n++; } return n; }
static unsigned hash(const char *s) { unsigned h = 5381; int c; while ((c = *s++) != 0) h = h * 33 + c; return h; }
static char sieve[1000];

static int many(int a, int b, int c, int d, int e, int f, int g, int h, int i, int j)
{
	int k = a*b + c*d, l = e*f + g*h, m = i*j + a*j, n = b*i - c*h;
	int o = (a+b)*(c+d)*(e+f) - (g+h)*(i+j), p = (k^l) + (m^n);
	return ((k+l)*(m-n) + (o^p)) * ((a-b)*(c-d) + ((e-f)*(g-h) + (i-j)*(k-(l+(m*(n+(o-p)))))));
}

int main(void)
{
	int i, j, n;
	unsigned u;
	char buf[20];

	show("fib", fib(15)); show("ack", ack(2, 5));
	for (i = -1; i < 12; i++) show("dense", dense(i));
	show("sparse", sparse(-2000000000) * 100 + sparse(-5) * 10 + sparse(77));
	show("sparse", sparse(1000) * 1000 + sparse(65536) * 100 + sparse(2000000000) * 10 + sparse(3));
	show("uswitch", uswitch(0x80000000u) * 1000 + uswitch(5) * 100 + uswitch(~0u) * 10 + uswitch(7));
	n = (bump(0) && bump(1)) + 2 * (bump(1) || bump(0)) + 4 * (bump(1) && bump(1)) + 8 * !(bump(0) || bump(0));
	show("logic", n * 100 + side);
	show("vowels", vowels("the quick brown fox jumps over the lazy dog"));
	show("hash", hash("NS32016\t\001\377\\\"'")); 
	for (i = 2, n = 0; i < 1000; i++) { if (sieve[i]) continue; n++; for (j = i + i; j < 1000; j += i) sieve[j] = 1; }
	show("primes", n);
	i = 0; do { if (i == 5) break; i++; } while (1); show("do", i);
	i = 0; again: i += 3; if (i < 20) goto again; show("goto", i);
	for (u = 10, n = 0; u-- > 0; ) n += u; show("down", n);
	for (i = 0; i < 19; i++) buf[i] = 'a' + i; buf[i] = 0; put(buf); putchar('\n');
	show("many", many(1, 2, 3, 4, 5, 6, 7, 8, 9, 10)); show("many", many(-7, 99, 3, -44, 5, 1000, 7, 8888, -9, 17));
	i = 5; i = (i++, i + 2); show("comma", i);
	show("cond", (i > 3 ? i < 9 ? 1 : 2 : 3) + (n ? 10 : 20));
	return 0;
}
