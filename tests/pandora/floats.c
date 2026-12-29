/* Sums and products of variables and larger expressions, and 32 by 32 bits giving 64 */
#include "testio.h"
typedef unsigned long long ull;
static double c1 = 0.5, c2 = -1.25, c3 = 3.0, a[4] = { 1.5, -2.25, 4.0, 0.125 };
static float f1 = 0.75f, f2 = -2.5f;
static void putd(double d) { union { double d; int w[2]; } u; u.d = d; show("lo", u.w[0]); show("hi", u.w[1]); }
static double poly(double x) { return c1 + x * (c2 + x * (c3 + x * (c1 + x * c2))); }
static double mixed(double x, double y, double z, double *p) { return x + y * z - (p[1] + p[2] * x) * (y - z * p[3]) / (x + p[0] * y); }
static double call(double x) { return c3 + poly(x) * x + x * (c1 - poly(c2 * x)); }
static float single(float x) { return f1 + x * (f2 + x * (f1 - x * f2)); }
static double assign(double x) { double s = 1; int i; for (i = 0; i < 4; i++) { s = s + a[i] * x; s = a[i] * (s - x); x += s * c1; } return s; }
static ull product(unsigned x, unsigned y) { return (ull)x * y; }
static ull sum(unsigned *p, unsigned *q, ull s) { int i; for (i = 0; i < 3; i++) s += (ull)p[i] * q[i]; return s; }
static ull other(int x, unsigned y, ull z) { return (ull)x * y + z * y + (ull)(y + 1) * (unsigned)(x - 5); }
static void putl(ull v) { show("low", (int)v); show("high", (int)(v >> 32)); }
int main(void)
{
	static unsigned v[] = { 0, 1, 0xffffffff, 0x80000000, 0x12345678, 65536, 0x9abcdef0 }; int i, j;
	for (i = 0; i < 4; i++) { putd(poly(a[i])); putd(mixed(a[i], c2, a[3 - i], a)); putd(call(a[i])); putd(single((float)a[i])); putd(assign(a[i])); }
	for (i = 0; i < 7; i++) for (j = 0; j < 7; j++) { putl(product(v[i], v[j])); putl(other((int)v[i], v[j], product(v[j], v[i]))); }
	putl(sum(v + 2, v + 4, 0xfedcba9876543210ULL));
#ifdef __ns32k__
	{ int n; double d = 2.5, e; __asm__("roundld %1,%0" : "=r" (n) : "f" (d * c3)); show("round", n); __asm__("negl %1,%0" : "=f" (e) : "f" (d)); putd(e); }
#else
	show("round", 8); putd(-2.5);
#endif
	return 0;
}
