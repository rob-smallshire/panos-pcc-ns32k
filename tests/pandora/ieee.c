/*
 * Infinities, NaNs, signed zeros and overflow in every operation, with the option --ieee. The numbers are kept away from
 * denormal results, which are zeros on the 32016. A NaN's sign and bits aren't compared.
 */
#include "testio.h"

union number { double d; unsigned w[2]; };
union small { float f; unsigned w; };

#define INF 1e999
#define COUNT 22

/* volatile, so that the compiler must leave the work to the program */
volatile unsigned bits[COUNT][2] = {
	{ 0, 0x7ff00000 }, { 0, 0xfff00000 }, { 0, 0x7ff80000 }, { 0, 0 }, { 0, 0x80000000 },
	{ 0, 0x3ff00000 }, { 0, 0xbff00000 }, { 0xffffffff, 0x7fefffff }, { 0xffffffff, 0xffefffff },
	{ 0, 0x00100000 }, { 0, 0x80100000 }, { 0, 0x7fe00000 }, { 0, 0x7fd00000 }, { 0x12345678, 0x7fe23456 },
	{ 0, 0x47f00000 }, { 0xe0000000, 0x47efffff }, { 0xf0000000, 0x47efffff }, { 0xefffffff, 0x47efffff },
	{ 0, 0x41e00000 }, { 0, 0xc1e00000 }, { 0x55555555, 0x3fd55555 }, { 0, 0x41f00000 },
};

static double get(int i)
{
	union number u;

	u.w[0] = bits[i][0];
	u.w[1] = bits[i][1];
	return u.d;
}

static void out(double d)
{
	union number u;

	u.d = d;
	if ((u.w[1] & 0x7fffffff) > 0x7ff00000)
		put("nan");
	else if ((u.w[1] & 0x7ff00000) == 0 && (u.w[1] << 1 | u.w[0]))
		put(u.w[1] >> 31 ? "tiny" : "tiny");
	else {
		hex(u.w[1]);
		hex(u.w[0]);
	}
	putchar(' ');
}

static void outf(float f)
{
	union small u;

	u.f = f;
	if ((u.w & 0x7fffffff) > 0x7f800000)
		put("nan");
	else
		hex(u.w);
	putchar(' ');
}

/* Is the product or quotient one that the 32016 can hold? */
static int large(int i, int j, int divide)
{
	int a = bits[i][1] >> 20 & 0x7ff, b = bits[j][1] >> 20 & 0x7ff, e;

	if (a == 0 || b == 0 || a == 0x7ff || b == 0x7ff)
		return 1;
	e = divide ? a - b + 1023 : a + b - 1023;
	return e > 1;
}

/* Every way of using a comparison */
static int order(double x, double y)
{
	int r = 0;

	if (x < y) r |= 1;
	if (!(x < y)) r |= 2;
	if (x <= y) r |= 4;
	if (!(x <= y)) r |= 8;
	if (x > y) r |= 16;
	if (!(x > y)) r |= 32;
	if (x >= y) r |= 64;
	if (!(x >= y)) r |= 128;
	if (x == y) r |= 256;
	if (x != y) r |= 512;
	r |= (x < y) << 10 | (x <= y) << 11 | (x > y) << 12 | (x >= y) << 13 | (x == y) << 14 | (x != y) << 15;
	r |= !(x < y) << 16 | (x < y && y > x) << 17 | (x >= y || y <= x) << 18 | (x >= y ? 1 : 0) << 19;
	while (x > y) {
		r |= 1 << 20;
		break;
	}
	r |= ((x == y) == 0) << 21 | ((x < y) != 1) << 22;
	return r;
}

static int truth(double x, float f)
{
	int r = 0;
	_Bool b = x, c = f;

	if (x) r |= 1;
	if (!x) r |= 2;
	if (x && f) r |= 4;
	if (f || x) r |= 8;
	return r | b << 4 | c << 5 | !x << 6 | !!f << 7;
}

static double many(int n, double a, double b, float f, double c)
{
	double s = 0;

	while (n--)
		s += a * b - f / c;
	return s;
}

static const double constants[] = {
	INF, -INF, INF * 2, INF * -INF, 1 / INF, -1 / INF, INF - INF, 0.0 * -3.0, -0.0 + -0.0, -0.0 + 0.0, 1e308, 1e308 * 10,
	0.1e309, 17976931348623157e292, -1e308 * 1e308, INF / 0.5, 123456789012345678901234567890e-20,
};
static const int answers[] = {
	0.0 < -1.0, 0.0 > -1.0, -1.0 < 0.0, -0.0 < 1.0, 0.0 == -0.0, 0.0 < -INF, INF > 0.0, -INF < 0.0, INF * 0 != 1.0,
	INF * 0 == 1.0, INF * 0 < 1.0, INF * 0 != INF * 0, INF == INF, -INF == INF, -INF <= INF, 1e308 < INF,
};

int main(void)
{
	double x, y, s;
	float f, g;
	int i, j;

	for (i = 0; i < sizeof constants / sizeof constants[0]; i++)
		out(constants[i]);
	for (i = 0; i < sizeof answers / sizeof answers[0]; i++)
		putchar('0' + answers[i]);
	putchar('\n');
	for (i = 0; i < COUNT; i++) {
		x = get(i);
		hex(bits[i][1]);
		putchar(' ');
		out(-x);
		f = x;		/* narrowed, with halfway cases */
		if (bits[i][1] << 1 >> 21 > 1023 - 126 || bits[i][1] << 1 == 0) {
			outf(f);
			outf(-f);
			out(f);
		} else
			f = 0;
		show("truth", truth(x, f));
		s = x;
		s++;
		out(s);
		s = x;
		out(s--);
		if (x > -2147483649.0 && x < 2147483648.0)
			hex((int)x);
		if (x >= 0 && x < 4294967296.0) {
			hex((unsigned)x);
			hex((unsigned short)(unsigned)x);
		}
		if (x > -9e18 && x < 9e18) {
			long long v = x;
			unsigned char c = f > 0 && f < 256 ? f : 7;

			hex(v >> 32);
			hex(v);
			hex(c);
		}
		putchar('\n');
		for (j = 0; j < COUNT; j++) {
			y = get(j);
			g = bits[j][1] << 1 >> 21 > 1023 - 126 ? y : 0;
			out(x + y);
			out(x - y);
			if (large(i, j, 0))
				out(x * y);
			if (large(i, j, 1))
				out(x / y);
			hex(order(x, y));
			putchar(' ');
			outf(f + g);
			outf(f - g);
			if (!(f * g < 1e-30f && f * g > -1e-30f) || f == 0 || g == 0)
				outf(f * g);
			if (!(f / g < 1e-30f && f / g > -1e-30f) || f == 0 || g == 0 || g - g != 0)
				outf(f / g);
			hex(order(f, y));
			s = x;
			s += g;
			s -= y;
			out(s);
			putchar('\n');
		}
	}
	out(many(3, 1e200, 1e200, 2.0f, 4.0));
	out(many(2, 3.0, 5.0, 2.0f, 4.0));
	out(many(1, 3.0, 5.0, 2.0f, 0.0));
	putchar('\n');
	return 0;
}
