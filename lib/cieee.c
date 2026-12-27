/*
 * Floating point with infinities, NaNs and signed zeros, as IEEE 754 has them, for programs compiled with --ieee: PCC
 * then calls these functions rather than use the FPU, the NS32081, which traps them, and overflow. They look at the
 * bits, and give the FPU only what it can do. Denormal numbers are zeros here, but for comparing.
 *
 * This file must itself be compiled without --ieee.
 */
typedef unsigned int word;

union number {
	double d;
	word w[2];		/* low half first */
};

union small {
	float f;
	word w;
};

#define SIGN 0x80000000
#define EXPONENT(u) ((u).w[1] >> 20 & 0x7ff)
#define SPECIAL 0x7ff		/* the exponent of an infinity or a NaN */
#define HIGH_INFINITY 0x7ff00000
#define HIGH_NAN 0x7ff80000
#define ISNAN(u) (((u).w[1] << 1 | ((u).w[0] != 0)) > 0xffe00000)

/* A zero, infinity or NaN */
static double make(word high)
{
	union number r;

	r.w[1] = high;
	r.w[0] = 0;
	return r.d;
}

/* x * 2^n, where x is an ordinary number */
static double scale(double x, int n)
{
	union number r;
	int e;

	r.d = x;
	e = EXPONENT(r) + n;
	if (e >= SPECIAL)
		return make((r.w[1] & SIGN) | HIGH_INFINITY);
	if (e <= 0)
		return make(r.w[1] & SIGN);
	r.w[1] = (r.w[1] & 0x800fffff) | e << 20;
	return r.d;
}

double __negdf2(double x)
{
	union number a;

	a.d = x;
	a.w[1] ^= SIGN;
	return a.d;
}

double __adddf3(double x, double y)
{
	union number a, b;
	word ea, eb;
	double sum;

	a.d = x;
	b.d = y;
	ea = EXPONENT(a);
	eb = EXPONENT(b);
	if (ea - 1 < 0x7fd && eb - 1 < 0x7fd)	/* neither is special or a zero, and the sum can't be too large */
		return x + y;
	if (ea == SPECIAL || eb == SPECIAL) {
		if (ISNAN(a))
			return x;
		if (ISNAN(b))
			return y;
		if (ea == eb && a.w[1] != b.w[1])
			return make(HIGH_NAN);
		return ea == SPECIAL ? x : y;
	}
	if (ea == 0)
		return eb == 0 ? make(a.w[1] & b.w[1] & SIGN) : y;
	if (eb == 0)
		return x;
	/* One is so large that the other can only matter if it can be halved too */
	sum = scale(x, -2) + scale(y, -2);
	return sum == 0 ? sum : scale(sum, 2);
}

double __subdf3(double x, double y)
{
	return __adddf3(x, __negdf2(y));
}

double __muldf3(double x, double y)
{
	union number a, b;
	word ea, eb, sign;

	a.d = x;
	b.d = y;
	ea = EXPONENT(a);
	eb = EXPONENT(b);
	if (ea - 1 < 0x7fe && eb - 1 < 0x7fe) {
		if (ea + eb - 1026 < 2042)
			return x * y;
		return scale(scale(x, 1023 - (int)ea) * scale(y, 1023 - (int)eb), (int)(ea + eb) - 2046);
	}
	sign = (a.w[1] ^ b.w[1]) & SIGN;
	if (ISNAN(a))
		return x;
	if (ISNAN(b))
		return y;
	if (ea == SPECIAL || eb == SPECIAL)
		return make(ea == 0 || eb == 0 ? HIGH_NAN : sign | HIGH_INFINITY);
	return make(sign);
}

double __divdf3(double x, double y)
{
	union number a, b;
	word ea, eb, sign;

	a.d = x;
	b.d = y;
	ea = EXPONENT(a);
	eb = EXPONENT(b);
	if (ea - 1 < 0x7fe && eb - 1 < 0x7fe) {
		if (ea - eb + 1020 < 2042)
			return x / y;
		return scale(scale(x, 1023 - (int)ea) / scale(y, 1023 - (int)eb), (int)ea - (int)eb);
	}
	sign = (a.w[1] ^ b.w[1]) & SIGN;
	if (ISNAN(a))
		return x;
	if (ISNAN(b))
		return y;
	if (ea == eb)		/* both infinite, or both zero */
		return make(HIGH_NAN);
	return make(ea == SPECIAL || eb == 0 ? sign | HIGH_INFINITY : sign);
}

/* -1, 0 or 1 as x is less than, equal to or greater than y; 2 if either is a NaN */
int __unordcmp(double x, double y)
{
	union number a, b;
	int less;

	a.d = x;
	b.d = y;
	if (ISNAN(a) || ISNAN(b))
		return 2;
	if (a.w[1] == b.w[1]) {
		if (a.w[0] == b.w[0])
			return 0;
		less = a.w[0] < b.w[0];
	} else if ((a.w[1] ^ b.w[1]) & SIGN) {
		if (((a.w[1] | b.w[1]) << 1 | a.w[0] | b.w[0]) == 0)
			return 0;
		return a.w[1] & SIGN ? -1 : 1;
	} else
		less = a.w[1] < b.w[1];
	return less == (int)(a.w[1] >> 31) ? 1 : -1;
}

float __truncdfsf2(double x)
{
	union number a;
	union small r;
	word high;

	a.d = x;
	high = a.w[1] & ~SIGN;
	if (high < 0x38000000)			/* less than half of the smallest */
		r.w = 0;
	else if (high < 0x47efffff || (high == 0x47efffff && a.w[0] < 0xf0000000)) {
		r.f = (float)x;
		if (r.w << 1)
			return r.f;
	} else
		r.w = ISNAN(a) ? 0x7fc00000 : 0x7f800000;
	r.w |= a.w[1] & SIGN;
	return r.f;
}

double __extendsfdf2(float x)
{
	union small a;
	word e;

	a.f = x;
	e = a.w >> 23 & 0xff;
	if (e - 1 < 0xfe)
		return x;
	if (e == 0)
		return make(a.w & SIGN);
	return make((a.w & SIGN) | HIGH_INFINITY | (a.w << 9 ? 0x80000 : 0));
}

/* C gives a number too large for an integer no meaning. This is what many computers do. */
int __fixdfsi(double x)
{
	union number a;
	word e;

	a.d = x;
	e = EXPONENT(a);
	if (e < 1023)
		return 0;
	return e < 1023 + 31 ? (int)x : (int)SIGN;
}

unsigned int __fixunsdfsi(double x)
{
	union number a;
	word e;

	a.d = x;
	e = EXPONENT(a);
	if (e < 1023)
		return 0;
	if (e < 1023 + 31)
		return (word)(int)x;
	return e == 1023 + 31 && !(a.w[1] & SIGN) ? (word)x : SIGN;
}

float __negsf2(float x)
{
	union small a;

	a.f = x;
	a.w ^= SIGN;
	return a.f;
}

/* A double has more than twice the bits of a float, so rounding to it first doesn't change the result */
float __addsf3(float x, float y) { return __truncdfsf2(__adddf3(__extendsfdf2(x), __extendsfdf2(y))); }
float __subsf3(float x, float y) { return __truncdfsf2(__subdf3(__extendsfdf2(x), __extendsfdf2(y))); }
float __mulsf3(float x, float y) { return __truncdfsf2(__muldf3(__extendsfdf2(x), __extendsfdf2(y))); }
float __divsf3(float x, float y) { return __truncdfsf2(__divdf3(__extendsfdf2(x), __extendsfdf2(y))); }
