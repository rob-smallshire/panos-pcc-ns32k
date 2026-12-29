/*
 * The functions of <math.h> whose results are exact, or rounded once. The NS32081 has no square root, and traps
 * infinities, NaNs and denormal numbers, so these look for them in the bits. Its own results are never any of them.
 */
#include <float.h>
#include <limits.h>
#include "math_private.h"
#define WANT_SQRT
#include "maths_tables.h"

#define SIGN 0x80000000
#define TWO52 4503599627370496.0

double nan(const char *tag) { return NAN; }
float nanf(const char *tag) { return NAN; }

double _overflow(int negative)
{
	errno = ERANGE;
	if (_ieee)
		return negative ? -1e999 : 1e999;	/* INFINITY is a float, and widening it traps */
	return negative ? -HUGE_VAL : HUGE_VAL;
}

double _underflow(int negative)
{
	errno = ERANGE;
	return negative ? -0.0 : 0.0;
}

double _invalid(void)
{
	errno = EDOM;
	return NAN;
}

int _classify(double x)
{
	unsigned int high, low;

	EXTRACT_WORDS(high, low, x);
	high &= ~SIGN;
	if (high >= 0x7ff00000)
		return (high & 0xfffff) | low ? FP_NAN : FP_INFINITE;
	return high >= 0x100000 ? FP_NORMAL : high | low ? FP_SUBNORMAL : FP_ZERO;
}

int _classifyf(float x)
{
	union { float f; unsigned int w; } u;

	u.f = x;
	u.w &= ~SIGN;
	if (u.w >= 0x7f800000)
		return u.w > 0x7f800000 ? FP_NAN : FP_INFINITE;
	return u.w >= 0x800000 ? FP_NORMAL : u.w ? FP_SUBNORMAL : FP_ZERO;
}

int _signbit(double x)
{
	unsigned int high;

	GET_HIGH_WORD(high, x);
	return high >> 31;
}

int _signbitf(float x)
{
	union { float f; unsigned int w; } u;

	u.f = x;
	return u.w >> 31;
}

/* A float as a double, whatever it is */
double _widen(float x)
{
	union { float f; unsigned int w; } u;
	union words r;
	int exponent;

	u.f = x;
	exponent = u.w >> 23 & 0xff;
	if ((exponent != 0 && exponent != 255) || u.w << 1 == 0)
		return x;
	r.w[1] = u.w & SIGN;
	u.w &= 0x7fffff;
	if (exponent == 255)
		exponent = 2047;
	else {
		for (exponent = 897; !(u.w & 0x800000); exponent--)
			u.w <<= 1;
		u.w &= 0x7fffff;
	}
	r.w[1] |= exponent << 20 | u.w >> 3;
	r.w[0] = u.w << 29;
	return r.d;
}

/* -1, 0 or 1 as x is less than, equal to or greater than y; 2 if either is a NaN */
int _compare(double x, double y)
{
	union words a, b;
	int less;

	if (_classify(x) == FP_NAN || _classify(y) == FP_NAN)
		return 2;
	a.d = x;
	b.d = y;
	if (((a.w[1] | b.w[1]) << 1 | a.w[0] | b.w[0]) == 0 || (a.w[1] == b.w[1] && a.w[0] == b.w[0]))
		return 0;
	if ((a.w[1] ^ b.w[1]) & SIGN)
		return a.w[1] & SIGN ? -1 : 1;
	less = a.w[1] != b.w[1] ? a.w[1] < b.w[1] : a.w[0] < b.w[0];
	return less == (int)(a.w[1] >> 31) ? 1 : -1;
}

double fabs(double x)
{
	union words u;

	u.d = x;
	u.w[1] &= ~SIGN;
	return u.d;
}

double copysign(double x, double y)
{
	union words u;
	unsigned int high;

	GET_HIGH_WORD(high, y);
	u.d = x;
	u.w[1] = (u.w[1] & ~SIGN) | (high & SIGN);
	return u.d;
}

double fmax(double x, double y)
{
	int order = _compare(x, y);

	if (order == 0)
		return _signbit(x) ? y : x;
	return order == 1 || (order == 2 && _classify(y) == FP_NAN) ? x : y;
}

double fmin(double x, double y)
{
	int order = _compare(x, y);

	if (order == 0)
		return _signbit(x) ? x : y;
	return order == -1 || (order == 2 && _classify(y) == FP_NAN) ? x : y;
}

/* There are no denormal numbers here, so the smallest number next to zero is DBL_MIN */
double nextafter(double x, double y)
{
	union words u;
	int order = _compare(x, y);

	if (order == 2)
		return NAN;
	if (order == 0)
		return y;
	u.d = x;
	if (_classify(x) == FP_ZERO) {
		u.w[1] = (order > 0 ? SIGN : 0) | 0x100000;
		u.w[0] = 0;
	} else if ((order < 0) == !(u.w[1] & SIGN)) {
		if (++u.w[0] == 0)
			u.w[1]++;
		if ((u.w[1] & ~SIGN) == 0x7ff00000)
			errno = ERANGE;
	} else {
		if (u.w[0]-- == 0)
			u.w[1]--;
		if ((u.w[1] & ~SIGN) < 0x100000)
			return _underflow(u.w[1] >> 31);
	}
	return u.d;
}

/* The exponent field of a finite number that isn't zero, which a denormal number is given too */
static int exponent(union words *u)
{
	int e = u->w[1] >> 20 & 0x7ff;
	unsigned int sign = u->w[1] & SIGN;

	if (e)
		return e;
	for (e = 1; !(u->w[1] & 0x100000); e--) {
		u->w[1] = u->w[1] << 1 | u->w[0] >> 31;
		u->w[0] <<= 1;
	}
	u->w[1] = (u->w[1] & 0xfffff) | sign;
	return e;
}

double frexp(double x, int *e)
{
	union words u;

	*e = 0;
	if (!isfinite(x) || _classify(x) == FP_ZERO)
		return x;
	u.d = x;
	*e = exponent(&u) - 1022;
	u.w[1] = (u.w[1] & 0x800fffff) | 1022 << 20;
	return u.d;
}

double ldexp(double x, int n)
{
	union words u;
	int e;

	u.d = x;
	e = u.w[1] >> 20 & 0x7ff;
	if (e > 0 && e < 2047 && e + n > 0 && e + n < 2047 && n < 5000) {	/* nearly always */
		u.w[1] += (unsigned int)n << 20;
		return u.d;
	}
	if (!isfinite(x) || _classify(x) == FP_ZERO)
		return x;
	if (n > 5000)
		n = 5000;
	if (n < -5000)
		n = -5000;
	n += exponent(&u);
	if (n > 2046)
		return _overflow(u.w[1] >> 31);
	if (n < 1)
		return _underflow(u.w[1] >> 31);
	u.w[1] = (u.w[1] & 0x800fffff) | (unsigned int)n << 20;
	return u.d;
}

double scalbn(double x, int n)
{
	return ldexp(x, n);
}

double scalbln(double x, long n)
{
	return ldexp(x, (int)n);
}

int ilogb(double x)
{
	union words u;

	switch (_classify(x)) {
	case FP_ZERO:
		errno = EDOM;
		return FP_ILOGB0;
	case FP_NAN:
		errno = EDOM;
		return FP_ILOGBNAN;
	case FP_INFINITE:
		errno = EDOM;
		return INT_MAX;
	}
	u.d = x;
	return exponent(&u) - 1023;
}

double logb(double x)
{
	if (!isfinite(x))
		return fabs(x);
	if (_classify(x) == FP_ZERO)
		return _overflow(1);
	return ilogb(x);
}

/* The FPU's own conversion does the numbers that fit an int */
double trunc(double x)
{
	union words u;
	int bits;			/* of the fraction that are part of the whole number */

	u.d = x;
	bits = (int)(u.w[1] >> 20 & 0x7ff) - 1023;
	if (bits < 0) {
		u.w[1] &= SIGN;
		u.w[0] = 0;
		return u.d;
	}
	if (bits < 31)
		return (double)(int)x;
	if (bits < 52)
		u.w[0] &= ~(0xffffffffu >> (bits - 20));
	return u.d;
}

/* Is it so large, or not a number, that it has no fraction? */
static int whole(double x)
{
	unsigned int high;

	GET_HIGH_WORD(high, x);
	return (high & ~SIGN) >= 0x43300000;
}

double floor(double x)
{
	double t = trunc(x);

	return whole(x) || t <= x ? t : t - 1;
}

double ceil(double x)
{
	double t = trunc(x);

	return whole(x) || t >= x ? t : copysign(t + 1, x);
}

/* Halves go away from zero */
double round(double x)
{
	double t = trunc(x);

	return whole(x) || fabs(x - t) < 0.5 ? t : t + copysign(1, x);
}

/* Halves go to the even number, as the FPU rounds sums. Here the last place of the sum is worth 1. */
double rint(double x)
{
	double t;

	if (whole(x))
		return x;
	t = fabs(x) + TWO52;
	t -= TWO52;
	return copysign(t, x);
}

double nearbyint(double x)
{
	return rint(x);
}

/* A number too large gives the limit, as the FPU would trap */
static long tolong(double x)
{
	if (_compare(x, 2147483648.0) < 0 && _compare(x, -2147483649.0) > 0)
		return (long)x;
	errno = ERANGE;
	return _signbit(x) ? INT_MIN : INT_MAX;		/* the same here */
}

static long long tolonglong(double x)
{
	if (_compare(x, 9223372036854775808.0) < 0 && _compare(x, -9223372036854775808.0) >= 0 && _classify(x) != FP_NAN)
		return (long long)x;
	errno = ERANGE;
	return _signbit(x) ? LLONG_MIN : LLONG_MAX;
}

long lround(double x) { return tolong(round(x)); }
long lrint(double x) { return tolong(rint(x)); }
long long llround(double x) { return tolonglong(round(x)); }
long long llrint(double x) { return tolonglong(rint(x)); }

double modf(double x, double *t)
{
	*t = trunc(x);
	if (_classify(x) == FP_INFINITE)
		return copysign(0, x);
	return whole(x) ? (_classify(x) == FP_NAN ? x : copysign(0, x)) : copysign(x - *t, x);
}

/* The remainder of positive numbers, and the last 31 bits of the quotient. Each subtraction is exact, so it is too. */
static double divide(double x, double y, unsigned int *quotient)
{
	double step;
	int ex, ey;

	*quotient = 0;
	(void)frexp(y, &ey);
	while (x >= y) {
		(void)frexp(x, &ex);
		ex -= ey;
		step = ldexp(y, ex);
		if (step > x)
			step = ldexp(y, --ex);
		x -= step;
		if (ex < 31)
			*quotient += 1u << ex;
	}
	return x;
}

/* What fmod and remainder make of the special cases; *done says that x was one */
static double special(double x, double y, int *done)
{
	*done = 1;
	if (_classify(x) == FP_NAN || _classify(y) == FP_NAN)
		return NAN;
	if (_classify(x) == FP_INFINITE || _classify(y) == FP_ZERO)
		return _invalid();
	if (_classify(y) == FP_INFINITE)
		return x;
	*done = 0;
	return 0;
}

double fmod(double x, double y)
{
	unsigned int quotient;
	int done;
	double r = special(x, y, &done);

	return done ? r : copysign(divide(fabs(x), fabs(y), &quotient), x);
}

double remquo(double x, double y, int *q)
{
	unsigned int quotient;
	int done, negative = _signbit(x) ^ _signbit(y);
	double r = special(x, y, &done);

	*q = 0;
	if (done)
		return r;
	y = fabs(y);
	r = divide(fabs(x), y, &quotient);
	if (r > y - r || (r == y - r && (quotient & 1))) {
		r -= y;
		quotient++;
	}
	quotient &= 0x7fffffff;
	*q = negative ? -(int)quotient : (int)quotient;
	return _signbit(x) ? -r : r;
}

double remainder(double x, double y)
{
	int quotient;

	return remquo(x, y, &quotient);
}

double fdim(double x, double y)
{
	int order = _compare(x, y);

	if (order == 2)
		return NAN;
	if (order <= 0)
		return 0;
	if (!isfinite(x) || !isfinite(y))
		return INFINITY;
	if (x / 2 - y / 2 > DBL_MAX / 2)
		return _overflow(0);
	return x - y;
}

/*
 * Three steps of Newton's method, from a table. Then y is the nearest number to the root, or next to it. To know which, take x and y as
 * whole numbers X and Y, with Y of 53 bits and X scaled as Y*Y. Y is right if E = Y*Y - X is less than Y and not less than -Y. E is so
 * small that its low 64 bits are enough, and those are cheap: X has none of the first 32, and there is an instruction for Y's low half.
 */
double sqrt(double x)
{
	union words u, v;
	union { unsigned long long all; unsigned int w[2]; } square;
	double y;
	unsigned int high, low, rest;
	int e, scale;

	u.d = x;
	high = u.w[1];
	if (high - 0x100000 >= 0x7fe00000) {	/* anything but a normal positive number */
		if (_classify(x) == FP_ZERO || _classify(x) == FP_NAN)
			return x;
		if (high & SIGN)
			return _invalid();
		if (!isfinite(x))
			return x;
		e = exponent(&u);		/* a denormal number, as 2^(e - 1024) times one from 1 to 4 */
		u.w[1] = (u.w[1] & 0xfffff) | (1024 - (e & 1)) << 20;
		return ldexp(sqrt(u.d), (e - 1024 + (e & 1)) / 2);
	}
	v.w[0] = 0;
	v.w[1] = (high >> 1) + sqrt_seeds[high >> 15 & 63];
	y = v.d;
	y = 0.5 * (y + x / y);
	y = 0.5 * (y + x / y);
	v.d = 0.5 * (y + x / y);
	low = v.w[0];
	scale = v.w[1];
	scale = (int)(high >> 20) + 1075 - (scale >> 20) * 2;	/* X has this many zeros at the end, 52 or 53 */
	if (scale < 52) {			/* it was rounded up to a power of 2: take the number before */
		v.w[0] = low = 0xffffffff;
		v.w[1]--;
		scale += 2;
	}
	high = (v.w[1] & 0xfffff) | 0x100000;
	square.all = (unsigned long long)low * low;
	e = square.w[1] + high * low * 2 - (u.w[0] << (scale - 32));
	rest = square.w[0];
	if ((int)(e + high + (rest + low < low)) < 0) {
		if (++v.w[0] == 0)
			v.w[1]++;
	} else if ((int)(e - high - (rest < low)) >= 0) {
		if (v.w[0]-- == 0)
			v.w[1]--;
	}
	return v.d;
}

/* x*y + z, rounded once. The sums are done on whole numbers of 128 bits. From musl, by Szabolcs Nagy: see LICENSE-maths.txt. */
struct number {
	unsigned long long m;		/* the fraction, times two */
	int e, sign;
};

static void unpack(struct number *n, double x)
{
	union words u;

	u.d = x;
	n->sign = u.w[1] >> 31;
	n->m = 0;
	n->e = 0;
	if (_classify(x) == FP_ZERO)
		return;
	n->e = exponent(&u) - 1076;
	n->m = ((unsigned long long)((u.w[1] & 0xfffff) | 0x100000) << 32 | u.w[0]) << 1;
}

double fma(double x, double y, double z)
{
	struct number a, b, c;
	unsigned long long high, low, middle, zhigh = 0, zlow = 0, t;
	unsigned int al, ah, bl, bh;
	int e, d, sign;

	if (!isfinite(x) || !isfinite(y)) {
		if (_classify(x) == FP_NAN || _classify(y) == FP_NAN || _classify(z) == FP_NAN)
			return NAN;
		sign = _signbit(x) ^ _signbit(y);
		if (_classify(x) == FP_ZERO || _classify(y) == FP_ZERO || (_classify(z) == FP_INFINITE && _signbit(z) != sign))
			return _invalid();
		return copysign(INFINITY, sign ? -1.0 : 1.0);
	}
	if (!isfinite(z))
		return z;
	if (_classify(x) == FP_ZERO || _classify(y) == FP_ZERO)
		return x * y + z;
	unpack(&a, x);
	unpack(&b, y);
	unpack(&c, z);

	al = (unsigned int)a.m, ah = (unsigned int)(a.m >> 32);
	bl = (unsigned int)b.m, bh = (unsigned int)(b.m >> 32);
	t = (unsigned long long)al * bl;
	middle = (unsigned long long)al * bh + (unsigned long long)ah * bl;
	low = t + (middle << 32);
	high = (unsigned long long)ah * bh + (middle >> 32) + (t > low);
	e = a.e + b.e;

	/* shift one or the other to the same scale; the last bit says whether any that were lost were set */
	d = c.e - e;
	if (c.m == 0)
		;
	else if (d >= 64) {
		zhigh = c.m;
		e = c.e - 64;
		d -= 64;
		if (d >= 64) {
			low = 1;
			high = 0;
		} else if (d > 0) {
			low = high << (64 - d) | low >> d | (low << (64 - d) != 0);
			high >>= d;
		}
	} else if (d > 0) {
		zlow = c.m << d;
		zhigh = c.m >> (64 - d);
	} else if (d == 0)
		zlow = c.m;
	else if (d > -64)
		zlow = c.m >> -d | (c.m << (64 + d) != 0);
	else
		zlow = 1;

	sign = a.sign ^ b.sign;
	if (sign == c.sign) {
		low += zlow;
		high += zhigh + (low < zlow);
	} else {
		t = low;
		low -= zlow;
		high = high - zhigh - (t < low);
		if (high >> 63) {
			low = -low;
			high = -high - (low != 0);
			sign = !sign;
		}
	}
	if (high) {
		e += 64;
		for (d = 0; !(high >> 62); d++) {
			high = high << 1 | low >> 63;
			low <<= 1;
		}
		high |= low != 0;
	} else if (low) {
		d = 0;
		if (low >> 63) {
			low = low >> 1 | (low & 1);
			d = -1;
		} else
			for (; !(low >> 62); d++)
				low <<= 1;
		high = low;
	} else
		return 0;
	return ldexp(sign ? -(double)(long long)high : (double)(long long)high, e - d);
}

/* The same for float */
float _narrow(double x)
{
	union { float f; unsigned int w; } u;
	unsigned int high;
	float f;

	GET_HIGH_WORD(high, x);
	if ((high & ~SIGN) >= 0x7ff00000) {
		u.w = (high & SIGN) | (_classify(x) == FP_NAN ? 0x7fc00000 : 0x7f800000);
		return u.f;
	}
	if (fabs(x) >= 3.4028235677973366e+38) {	/* halfway from the largest to the next */
		errno = ERANGE;
		if (_ieee)
			return high & SIGN ? -INFINITY : INFINITY;
		return high & SIGN ? -HUGE_VALF : HUGE_VALF;
	}
	f = (float)x;
	if (f == 0 && x != 0)
		errno = ERANGE;
	return f;
}

float fabsf(float x)
{
	union { float f; unsigned int w; } u;

	u.f = x;
	u.w &= ~SIGN;
	return u.f;
}

float nexttowardf(float x, double y)
{
	union { float f; unsigned int w; } u;
	int order = _compare(_widen(x), y);

	if (order == 2)
		return __builtin_nanf("");
	if (order == 0)
		return _narrow(y);
	u.f = x;
	if (u.w << 1 == 0)
		u.w = (order > 0 ? SIGN : 0) | 0x800000;
	else {
		u.w += (order < 0) == !(u.w & SIGN) ? 1 : -1;
		if ((u.w & ~SIGN) == 0x7f800000)
			errno = ERANGE;
		else if ((u.w & ~SIGN) < 0x800000) {
			errno = ERANGE;
			u.w &= SIGN;
		}
	}
	return u.f;
}

float nextafterf(float x, float y)
{
	return nexttowardf(x, _widen(y));
}

float frexpf(float x, int *e) { return _narrow(frexp(_widen(x), e)); }
float ldexpf(float x, int n) { return _narrow(ldexp(_widen(x), n)); }
float scalbnf(float x, int n) { return _narrow(ldexp(_widen(x), n)); }
float scalblnf(float x, long n) { return _narrow(ldexp(_widen(x), (int)n)); }
int ilogbf(float x) { return ilogb(_widen(x)); }
long lroundf(float x) { return lround(_widen(x)); }
long lrintf(float x) { return lrint(_widen(x)); }
long long llroundf(float x) { return llround(_widen(x)); }
long long llrintf(float x) { return llrint(_widen(x)); }
float remquof(float x, float y, int *q) { return _narrow(remquo(_widen(x), _widen(y), q)); }

float modff(float x, float *t)
{
	double whole, part = modf(_widen(x), &whole);

	*t = _narrow(whole);
	return _narrow(part);
}

/* The product is exact in a double. If the sum isn't, an odd last bit keeps it from being rounded twice. */
float fmaf(float x, float y, float z)
{
	union words u;
	double product, sum, back, rest, c = _widen(z);

	if (!isfinite(x) || !isfinite(y) || !isfinite(z))
		return _narrow(fma(_widen(x), _widen(y), c));
	product = (double)x * y;
	sum = product + c;
	back = sum - product;
	rest = (product - (sum - back)) + (c - back);
	u.d = sum;
	if (rest != 0 && !(u.w[0] & 1)) {
		if ((rest > 0) == (sum > 0))
			u.w[0]++;
		else if (u.w[0]-- == 0)
			u.w[1]--;
	}
	return _narrow(u.d);
}

float floorf(float x) { return _narrow(floor(_widen(x))); }
float ceilf(float x) { return _narrow(ceil(_widen(x))); }
float truncf(float x) { return _narrow(trunc(_widen(x))); }
float roundf(float x) { return _narrow(round(_widen(x))); }
float rintf(float x) { return _narrow(rint(_widen(x))); }
float nearbyintf(float x) { return _narrow(nearbyint(_widen(x))); }
float sqrtf(float x) { return _narrow(sqrt(_widen(x))); }
float logbf(float x) { return _narrow(logb(_widen(x))); }
float fmodf(float x, float y) { return _narrow(fmod(_widen(x), _widen(y))); }
float remainderf(float x, float y) { return _narrow(remainder(_widen(x), _widen(y))); }
float copysignf(float x, float y) { return _narrow(copysign(_widen(x), _widen(y))); }
float fdimf(float x, float y) { return _narrow(fdim(_widen(x), _widen(y))); }
float fmaxf(float x, float y) { return _narrow(fmax(_widen(x), _widen(y))); }
float fminf(float x, float y) { return _narrow(fmin(_widen(x), _widen(y))); }
