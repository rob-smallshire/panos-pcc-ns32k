/* What Acorn's C library lacks of <math.h>. The NS32081 has no infinities and no denormal numbers. */
#include <errno.h>
#include <math.h>

union parts {
	double d;
	unsigned int w[2];		/* low half first */
};

#define EXPONENT(p) ((int)((p).w[1] >> 20 & 0x7ff))

double frexp(double x, int *exponent)
{
	union parts p;

	*exponent = 0;
	if (x == 0)
		return x;
	p.d = x;
	*exponent = EXPONENT(p) - 1022;
	p.w[1] = (p.w[1] & 0x800fffff) | 1022 << 20;
	return p.d;
}

double ldexp(double x, int n)
{
	union parts p;

	if (x == 0)
		return x;
	p.d = x;
	if (n > 5000)
		n = 5000;
	if (n < -5000)
		n = -5000;
	n += EXPONENT(p);
	if (n > 2046) {
		errno = ERANGE;
		return x < 0 ? -HUGE_VAL : HUGE_VAL;
	}
	if (n < 1) {
		errno = ERANGE;
		return 0;
	}
	p.w[1] = (p.w[1] & 0x800fffff) | (unsigned int)n << 20;
	return p.d;
}

double modf(double x, double *whole)
{
	union parts p;
	int bits;			/* of the fraction that are part of the whole number */

	p.d = x;
	bits = EXPONENT(p) - 1023;
	if (bits < 0) {
		p.w[1] &= 0x80000000;
		p.w[0] = 0;
		*whole = p.d;
		return x;
	}
	if (bits < 20) {
		p.w[1] &= ~(0xfffffu >> bits);
		p.w[0] = 0;
	} else if (bits < 52)
		p.w[0] &= ~(0xffffffffu >> (bits - 20));
	*whole = p.d;
	return x - p.d;
}

/* Every subtraction is exact, so the result is too */
double fmod(double x, double y)
{
	double left = fabs(x), step;
	int ex, ey;

	y = fabs(y);
	if (y == 0) {
		errno = EDOM;
		return 0;
	}
	(void)frexp(y, &ey);
	while (left >= y) {
		(void)frexp(left, &ex);
		step = ldexp(y, ex - ey);
		if (step > left)
			step = ldexp(y, ex - ey - 1);
		left -= step;
	}
	return x < 0 ? -left : left;
}
