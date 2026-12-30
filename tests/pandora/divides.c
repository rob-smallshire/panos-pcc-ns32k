/* 64-bit division: every path of lib/longlong.c, with the limits of each */
#include "testio.h"

typedef unsigned long long ull;
static ull numbers[] = {
	0, 1, 2, 9, 10, 0x7fffffff, 0x80000000, 0xffffffff, 0x100000000ULL, 0x100000001ULL, 0x1ffffffffULL, 0x17fffffffULL, 1000000007,
	999999999999ULL, 0x7fffffffffffffffULL, 0x8000000000000000ULL, 0x8000000000000001ULL, 0xffffffff00000000ULL, 0xfffffffffffffffeULL,
	0xffffffffffffffffULL, 0x123456789abcdefULL, 0xfedcba9876543210ULL, 0x80000000ffffffffULL, 0x3ffffffffffULL, 6700417
};
#define COUNT (sizeof numbers / sizeof numbers[0])

static void show64(char *name, ull v) { show(name, (unsigned int)(v >> 32)); show(name, (unsigned int)v); }

int main(void)
{
	unsigned int i, j, wrong = 0;
	ull sum = 0, a, b, q, r, seed = 88172645463325252ULL;
	ull signedsum = 0;

	for (i = 0; i < COUNT; i++) {
		for (j = 1; j < COUNT; j++) {
			a = numbers[i];
			b = numbers[j];
			q = a / b;
			r = a % b;
			if (r >= b || q * b + r != a)
				wrong++;
			sum = sum * 31 + q + r;
			if (a != 0x8000000000000000ULL || b != ~0ULL)	/* that has no answer: an x86 stops */
				signedsum = signedsum * 33 + (ull)((long long)a / (long long)b) - (ull)((long long)a % (long long)b);
		}
		show64("quotients", sum);
		show64("signed", signedsum);
	}
	for (i = 0; i < 400; i++) {
		seed ^= seed << 13;
		seed ^= seed >> 7;
		seed ^= seed << 17;
		a = seed >> (i & 31);
		b = (seed * 0x2545f4914f6cdd1dULL >> (i * 7 & 63)) | 1;
		if (i % 5 == 0)
			a = b * (a & 0xff) - (i & 1);
		q = a / b;
		r = a % b;
		if (r >= b || q * b + r != a)
			wrong++;
		sum = sum * 31 + q * 3 + r;
	}
	show64("random", sum);
	show("wrong", wrong);
	return 0;
}
