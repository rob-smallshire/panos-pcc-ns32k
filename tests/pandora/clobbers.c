/* An asm's operands, and their addresses, aren't in the registers that it changes */
#include "testio.h"

#ifdef __ns32k__
#define SUM(a, b, c, to, also) __asm__("movd %2,r0\n	addd %3,r0\n	movd %4,r1\n	addd r0,r1\n	movd r1,%0\n	movd r0,%1" \
	: "=m" (to), "=m" (also) : "m" (a), "m" (b), "m" (c) : "r0", "r1")
#define TWICE(a, to) __asm__("movd %1,r0\n	movd %1,r1\n	addd r0,r1\n	movd r1,%0" : "=r" (to) : "r" (a) : "r0", "r1")
#else
#define SUM(a, b, c, to, also) (also = a + b, to = also + c)
#define TWICE(a, to) (to = a * 2)
#endif

static int several(int *p, int n)
{
	int a = p[0], b = p[1], c = p[2], d, e, i;

	SUM(a, b, c, d, e);
	SUM(d, a, e, d, b);
	for (i = 0; i < n; i++) {
		SUM(p[0], p[i], b, p[1], c);
		TWICE(c, c);
		SUM(c, d, a, a, b);
	}
	return a + b * 3 + c * 5 + d * 7 + e;
}

int main(void)
{
	int v[4], i;

	for (i = 0; i < 4; i++)
		v[i] = i * 3 + 1;
	for (i = 0; i < 4; i++)
		show("several", several(v, i) + v[1]);
	return 0;
}
