/*
 * The mathematical functions, with ordinary and special arguments, printed as bits. tests/check-maths.sh compiles the
 * same library for this computer, checks it against others, and makes maths.expected; Panos must give the same bits.
 */
#include <errno.h>
#include <math.h>
#include <stdio.h>

union parts { double d; unsigned int w[2]; };
union fparts { float f; unsigned int w; };

struct one { const char *name; double (*function)(double); };
struct two { const char *name; double (*function)(double, double); };
struct onef { const char *name; float (*function)(float); };
struct twof { const char *name; float (*function)(float, float); };

struct one ones[] = {
	{"sin", sin}, {"cos", cos}, {"tan", tan}, {"asin", asin}, {"acos", acos}, {"atan", atan}, {"sinh", sinh},
	{"cosh", cosh}, {"tanh", tanh}, {"exp", exp}, {"exp2", exp2}, {"expm1", expm1}, {"log", log}, {"log2", log2},
	{"log10", log10}, {"log1p", log1p}, {"cbrt", cbrt}, {"asinh", asinh}, {"acosh", acosh}, {"atanh", atanh},
	{"erf", erf}, {"erfc", erfc}, {"lgamma", lgamma}, {"tgamma", tgamma}, {"sqrt", sqrt}, {"floor", floor},
	{"ceil", ceil}, {"trunc", trunc}, {"round", round}, {"rint", rint}, {"nearbyint", nearbyint}, {"fabs", fabs},
	{"logb", logb}, {0, 0}
};
struct two twos[] = {
	{"pow", pow}, {"atan2", atan2}, {"hypot", hypot}, {"fmod", fmod}, {"remainder", remainder}, {"copysign", copysign},
	{"nextafter", nextafter}, {"fdim", fdim}, {"fmax", fmax}, {"fmin", fmin}, {0, 0}
};
struct onef onefs[] = {
	{"sinf", sinf}, {"cosf", cosf}, {"tanf", tanf}, {"asinf", asinf}, {"acosf", acosf}, {"atanf", atanf},
	{"sinhf", sinhf}, {"coshf", coshf}, {"tanhf", tanhf}, {"expf", expf}, {"exp2f", exp2f}, {"expm1f", expm1f},
	{"logf", logf}, {"log2f", log2f}, {"log10f", log10f}, {"log1pf", log1pf}, {"cbrtf", cbrtf}, {"asinhf", asinhf},
	{"acoshf", acoshf}, {"atanhf", atanhf}, {"erff", erff}, {"erfcf", erfcf}, {"lgammaf", lgammaf},
	{"tgammaf", tgammaf}, {"sqrtf", sqrtf}, {"floorf", floorf}, {"ceilf", ceilf}, {"truncf", truncf},
	{"roundf", roundf}, {"rintf", rintf}, {"nearbyintf", nearbyintf}, {"fabsf", fabsf}, {"logbf", logbf}, {0, 0}
};
struct twof twofs[] = {
	{"powf", powf}, {"atan2f", atan2f}, {"hypotf", hypotf}, {"fmodf", fmodf}, {"remainderf", remainderf},
	{"copysignf", copysignf}, {"nextafterf", nextafterf}, {"fdimf", fdimf}, {"fmaxf", fmaxf}, {"fminf", fminf}, {0, 0}
};

unsigned int seed = 12345;

unsigned int next(void)
{
	seed ^= seed << 13;
	seed ^= seed >> 17;
	return seed ^= seed << 5;
}

/* A number between 1/4 and 8 in most cases, and of any size in others */
double any(int i)
{
	union parts u;
	unsigned int exponent = i % 4 == 3 ? next() % 2046 + 1 : 1021 + next() % 5;

	u.w[0] = next();
	u.w[1] = (next() & 0x800fffff) | exponent << 20;
	return u.d;
}

float anyf(int i)
{
	union fparts u;
	unsigned int exponent = i % 4 == 3 ? next() % 254 + 1 : 125 + next() % 5;

	u.w = (next() & 0x807fffff) | exponent << 23;
	return u.f;
}

void show(double x)
{
	union parts u;

	u.d = x;
	if (isnan(x))
		printf(" NaN");
	else
		printf(" %08X%08X", u.w[1], u.w[0]);
	if (errno)
		printf(errno == EDOM ? "D" : "R");
	errno = 0;
}

void showf(float x)
{
	union fparts u;

	u.f = x;
	if (isnan(x))
		printf(" NaN");
	else
		printf(" %08X", u.w);
	if (errno)
		printf(errno == EDOM ? "D" : "R");
	errno = 0;
}

double zero = 0;
#define COUNT 12

void functions(void)
{
	double special[COUNT];
	float specialf[COUNT];
	int i, j, k;

	special[0] = 0;
	special[1] = -zero;
	special[2] = INFINITY;
	special[3] = -INFINITY;
	special[4] = NAN;
	special[5] = 1;
	special[6] = -1;
	special[7] = 2.5;
	special[8] = -0.5;
	special[9] = 1e300;
	special[10] = -1e10;
	special[11] = 4;
	for (i = 0; i < COUNT; i++)
		if (i < 2 || i > 4)
			specialf[i] = i == 9 ? 1e38 : special[i];
	specialf[2] = INFINITY;		/* converting these at run time would trap */
	specialf[3] = -INFINITY;
	specialf[4] = NAN;
	for (i = 0; ones[i].name; i++) {
		printf("%s", ones[i].name);
		for (j = 0; j < COUNT; j++)
			show(ones[i].function(special[j]));
		for (j = 0; j < 24; j++)
			show(ones[i].function(j < 12 ? any(j) : fabs(any(j))));
		printf("\n%s", onefs[i].name);
		for (j = 0; j < COUNT; j++)
			showf(onefs[i].function(specialf[j]));
		for (j = 0; j < 12; j++)
			showf(onefs[i].function(j < 6 ? anyf(j) : fabsf(anyf(j))));
		printf("\n");
	}
	for (i = 0; twos[i].name; i++) {
		printf("%s", twos[i].name);
		for (j = 0; j < COUNT; j++)
			for (k = 0; k < COUNT; k++)
				show(twos[i].function(special[j], special[k]));
		for (j = 0; j < 24; j++) {
			double x = any(j), y = any(j >> 2);

			show(twos[i].function(i ? x : fabs(x), y));
		}
		printf("\n%s", twofs[i].name);
		for (j = 0; j < COUNT; j++)
			showf(twofs[i].function(specialf[j], specialf[(j * 5 + 1) % COUNT]));
		for (j = 0; j < 12; j++) {
			float x = anyf(j), y = anyf(j >> 2);

			showf(twofs[i].function(x, y));
		}
		printf("\n");
	}
}

void others(void)
{
	static double exact[] = {0.5, 1.5, 2.5, -0.5, -2.5, 2147483647.4, 2147483647.5, -2147483648.5, 0.49999999999999994,
	    4503599627370497.5, 1e18, 1e19};
	double x, y, z, whole;
	float part, a, b, c;
	int i, n;

	for (i = 0; i < sizeof exact / sizeof *exact; i++) {
		x = exact[i];
		printf("%g: %ld %ld %lld %lld", x, lround(x), lrint(x), llround(x), llrint(x));
		show(0);
		printf("\n");
	}
	printf("%ld %ld", lround(INFINITY), lrint(-INFINITY));
	show(0);
	for (i = 0; i < 24; i++) {
		x = any(i);
		y = any(i >> 2);
		z = i & 1 ? any(i) : -x * y;
		printf("\nfma");
		show(fma(x, y, z));
		a = anyf(0);
		b = anyf(0);
		c = anyf(0);
		showf(fmaf(a, b, c));
		printf(" remquo");
		show(remquo(x, y, &n));
		printf(" %d frexp", n);
		show(frexp(x, &n));
		printf(" %d ilogb %d modf", n, ilogb(x));
		show(modf(x, &whole));
		show(whole);
		printf(" scalbn");
		show(scalbn(x, (int)(next() % 200) - 100));
		showf(modff(anyf(0), &part));
		showf(part);
	}
	x = NAN;
	y = INFINITY;
	part = -INFINITY;
	printf("\n%d%d%d%d%d", isnan(x), isinf(x), isfinite(x), isnormal(x), !!signbit(part));
	printf(" %d%d%d%d%d", isnan(y), isinf(y), isfinite(y), isnormal(y), isinf(part));
	printf(" %d%d%d%d%d%d", isgreater(y, part), isless(y, part), isunordered(x, y), islessequal(x, x),
	    isgreaterequal(y, y), islessgreater(1.0, 2.0f));
	printf(" %d%d%d%d\n", isgreaterequal(x, 1.0), islessgreater(x, 1.0), islessequal(1.0, 1.0f), isgreater(-1.0, -2.0));
	printf("%f %f %f %d\n", x, y, -INFINITY, fpclassify(0.0f) == FP_ZERO);
	printf("%g %g %g %g\n", pow(10, 15), pow(2, 0.5), sqrtl(2.0L), exp2(-3));
}

#include <tgmath.h>

void generic(void)
{
	float f = 2;

	printf("%d %d %d %d %d\n", (int)sizeof sqrt(f), (int)sizeof sqrt(2.0), (int)sizeof sqrt(2), (int)sizeof pow(f, f),
	    (int)sizeof pow(f, 2.0));
	showf(sqrt(f));
	show(sqrt(2));
	showf(pow(f, f / 3));
	show(ldexp(3.0, 2));
	show(fma(f, 1.5, f));
	printf(" %ld\n", lround(f));
}

int main(void)
{
	functions();
	others();
	generic();
	return 0;
}
