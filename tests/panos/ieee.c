/*
 * What functions give for infinities, NaNs, zeros and results that are too large, in a program compiled with --ieee.
 * ieee.expected is from a modern computer with its own library: see tests/check-maths.sh.
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

/* These answers are exact, or special: others only show their sign */
static void show(double x)
{
	if (isnan(x))
		printf(" nan");
	else if (isinf(x))
		printf(x > 0 ? " inf" : " -inf");
	else if (x == 0)
		printf(signbit(x) ? " -0" : " 0");
	else if (x == floor(x) && fabs(x) < 1000)
		printf(" %g", x);
	else
		printf(x < 0 ? " -" : " +");
}

#define ONE(name) printf(#name); for (i = 0; i < COUNT; i++) show(name(v[i])); \
	printf("\n" #name "f"); for (i = 0; i < COUNT; i++) show(name##f((float)v[i])); printf("\n");
#define TWO(name) printf(#name); for (i = 0; i < COUNT; i++) { for (j = 0; j < COUNT; j++) show(name(v[i], v[j])); printf("\n"); }

int main(void)
{
	static const double v[] = { INFINITY, -INFINITY, NAN, 0.0, -0.0, 1, -1, 2, -2.5, 1000, -1000, 1e300 };
	enum { COUNT = sizeof v / sizeof v[0] };
	static const char *const numbers[] = { "1e400", "-1e400", "inf", "-Infinity", "nan", "1e308", "-1.7976931348623157e308",
	    "1.8e308", "infinite", "in", "n", "-0", "1e-400x", "+INFx" };
	volatile double big = 1e308, x;
	volatile float bigf = 1e38f;
	double whole;
	char *end, text[40];
	int i, j;

	ONE(exp) ONE(exp2) ONE(expm1) ONE(log) ONE(log2) ONE(log10) ONE(log1p) ONE(sqrt) ONE(cbrt)
	ONE(sin) ONE(cos) ONE(tan) ONE(asin) ONE(acos) ONE(atan) ONE(sinh) ONE(cosh) ONE(tanh) ONE(asinh) ONE(acosh) ONE(atanh)
	ONE(erf) ONE(erfc) ONE(floor) ONE(ceil) ONE(trunc) ONE(rint) ONE(round) ONE(fabs) ONE(logb) ONE(tgamma) ONE(lgamma)
	TWO(pow) TWO(atan2) TWO(hypot) TWO(fmod) TWO(copysign) TWO(fmax) TWO(fmin) TWO(fdim)
	printf("ldexp");
	for (i = 0; i < COUNT; i++)
		show(ldexp(v[i], 2000));
	printf("\nmodf");
	for (i = 0; i < COUNT; i++) {
		show(modf(v[i], &whole));
		show(whole);
	}
	printf("\nfma");
	show(fma(1e300, 1e300, 1)), show(fma(1e300, 1e300, -INFINITY)), show(fma(INFINITY, 0, 1));
	printf("\narithmetic");
	x = big * 10;
	show(x), show(-x), show(x - x), show(bigf * 10), show((float)big), show(x / 0.0), show(1 / -x), show(0 / (x - x));
	show(HUGE_VAL), show(-HUGE_VAL), show(HUGE_VALF), show(1 / HUGE_VAL);
	printf(" %d%d%d%d\n", x == HUGE_VAL, x > big, x != x, x - x != x - x);
	for (i = 0; i < sizeof numbers / sizeof numbers[0]; i++) {
		x = strtod(numbers[i], &end);
		printf("%s:", numbers[i]);
		show(x);
		printf(" [%s] %d\n", end, big < x);
	}
	x = INFINITY;
	printf("%f %e %g %F %8.2f|%-6g|%+g|%06g\n", x, -x, fabs(x - x), x, x, -x, x, x);
	x = big * 1.5;
	printf("%.17g %.3e %g\n", x, x, big);
	sprintf(text, "%.17g", x);
	printf("%d\n", strtod(text, NULL) == x);
	printf("%d %d %d\n", fpclassify(x) == FP_NORMAL, isfinite(x * 2), isunordered(x, x * 2 - x * 2));
	return 0;
}
