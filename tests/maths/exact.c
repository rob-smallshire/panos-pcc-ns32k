/* Compare the exact functions of lib/cmath.c with this computer's, for COUNT random arguments. See check-maths.sh. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <limits.h>
#include <float.h>
typedef unsigned long long u;
static u s = 88172645463325252ULL;
static u rnd(void) {
	s ^= s << 13;
	s ^= s >> 7;
	s ^= s << 17;
	return s * 2685821657736338717ULL;
}
static double b(u x) {
	double d;
	memcpy(&d, &x, 8);
	return d;
}
static u h(double d) {
	u x;
	memcpy(&x, &d, 8);
	return x;
}
static float bf(unsigned x) {
	float d;
	memcpy(&d, &x, 4);
	return d;
}
static unsigned hf(float d) {
	unsigned x;
	memcpy(&x, &d, 4);
	return x;
}
static int sub(double d) { return fpclassify(d) == FP_SUBNORMAL; }
#define D1(X) X(floor) X(ceil) X(trunc) X(round) X(rint) X(nearbyint) X(sqrt) X(fabs) X(logb)
#define D2(X) X(fmod) X(remainder) X(copysign) X(fdim) X(fmax) X(fmin) X(nextafter)
#define P1(n)                                                                                                          \
	double my_##n(double);                                                                                         \
	float my_##n##f(float);
#define P2(n)                                                                                                          \
	double my_##n(double, double);                                                                                 \
	float my_##n##f(float, float);
D1(P1)
D2(P2) double my_fma(double, double, double), my_remquo(double, double, int *), my_frexp(double, int *),
    my_ldexp(double, int), my_modf(double, double *);
float my_fmaf(float, float, float), my_modff(float, float *);
long my_lround(double), my_lrint(double);
long long my_llround(double), my_llrint(double);
int my_ilogb(double);
static long bad, n;
/* what we should give for the host's result */
static double adj(double r, int fin) {
	if (fin && isinf(r))
		return copysign(DBL_MAX, r);
	if (sub(r))
		return copysign(0, r);
	return r;
}
static float adjf(float r, int fin) {
	if (fin && isinf(r))
		return copysignf(FLT_MAX, r);
	if (fpclassify(r) == FP_SUBNORMAL)
		return copysignf(0, r);
	return r;
}
static void ck(const char *nm, double x, double y, double z, double got, double want) {
	n++;
	if (nm[0] == 'r' && got == 0 && want == 0 && fabs(y) == DBL_MIN)
		return; /* some versions of glibc give this the wrong sign */
	if (got == 0 && fabs(want) == DBL_MIN)
		return; /* rounded up from a denormal number */
	if (sub(got) || fabs(got) < FLT_MIN && nm[strlen(nm) - 1] == 'f' && strcmp(nm, "modf"))
		got = copysign(0, got);
	if (h(got) != h(want) && !(isnan(got) && isnan(want)) && bad++ < 40)
		printf("%s %a %a %a (%.17g): %a want %a\n", nm, x, y, z, x, got, want);
}
static double val(int k) {
	double v;
	switch (k % 8) {
	case 0:
		do
			v = b(rnd());
		while (sub(v) || isnan(v));
		return v;
	case 1:
		return (double)(long long)rnd() / 9.3e18 * 100;
	case 2:
		return ((int)(rnd() % 2001) - 1000) / 2.0;
	case 3:
		return ldexp(1 + (rnd() >> 12) * 0x1p-52, (int)(rnd() % 60) - 3) * (rnd() & 1 ? 1 : -1);
	case 4: {
		static double t[] = {0,
		                     -0.0,
		                     1,
		                     -1,
		                     0.5,
		                     -0.5,
		                     INFINITY,
		                     -INFINITY,
		                     DBL_MAX,
		                     -DBL_MAX,
		                     DBL_MIN,
		                     -DBL_MIN,
		                     0x1p52,
		                     0x1p53,
		                     0x1p31,
		                     -0x1p31,
		                     2147483647.5,
		                     2147483646.5,
		                     -2147483648.5,
		                     -2147483649.,
		                     0x1p63,
		                     -0x1p63,
		                     0x1p52 - 0.5,
		                     0.49999999999999994,
		                     -0.49999999999999994,
		                     2.5,
		                     1.5,
		                     NAN,
		                     4503599627370497.5,
		                     0x1p32,
		                     4294967295.5};
		return t[rnd() % 31];
	}
	case 5:
		return (double)(int)rnd();
	case 6:
		return ldexp((double)(rnd() >> 32), (int)(rnd() % 40) - 20);
	default:
		return b((rnd() & ~(0x7ffULL << 52)) | ((u)(1000 + rnd() % 50) << 52));
	}
}
static float valf(int k) {
	float v = (float)val(k);
	return fpclassify(v) == FP_SUBNORMAL ? 0 : v;
}
int main(int c, char **v) {
	long N = atol(v[1]);
	/* The hardest roots: next to halfway between two numbers */
	for (long i = 0; i < N; i++) {
		unsigned __int128 y = rnd() >> 11 | 1ULL << 52, square = (y * y + y) << 11;
		int zeros = square >> 116 ? 64 : 63;			/* the square of y + 1/2 has 106 or 105 bits, and 11 more here */
		u m = (u)(square >> zeros);
		for (int k = -1; k < 2; k++) {
			double x = ldexp((double)(m + k), (int)(rnd() % 1000) * 2 - 1000 + (zeros & 1));
			ck("sqrt", x, 0, 0, my_sqrt(x), sqrt(x));
		}
	}
	for (long i = 0; i < N; i++) {
		double x = val(rnd()), y = val(rnd()), z = val(rnd());
		float a = valf(rnd()), q = valf(rnd()), r = valf(rnd());
		int F = isfinite(x), F2 = F && isfinite(y);
#define T1(G)                                                                                                          \
	if (!(#G[0] == 'l' && !F))                                                                                     \
		ck(#G, x, 0, 0, my_##G(x), adj(G(x), F)), ck(#G "f", a, 0, 0, my_##G##f(a), adjf(G##f(a), isfinite(a)));
		D1(T1)
#define T2(G)                                                                                                          \
	if (strcmp(#G, "fmax") && strcmp(#G, "fmin") || x != y && a != q)                                              \
		if (#G[0] != 'n' || x != 0)                                                                            \
			ck(#G, x, y, 0, my_##G(x, y), adj(G(x, y), F2 &&#G[0] != 'n'));                                \
	if ((#G[0] != 'n' || a != 0) && a != q)                                                                        \
		ck(#G "f", a, q, 0, my_##G##f(a, q), adjf(G##f(a, q), isfinite(a) && isfinite(q) && #G[0] != 'n'));
		D2(T2)
		if (i & 1)
			z = -x * y * (1 + ((int)(rnd() % 5) - 2) * 0x1p-52);
		if (i & 2)
			r = -a * q;
		if (sub(z))
			z = 0;
		if (fpclassify(r) == FP_SUBNORMAL)
			r = 0;
		double w = fma(x, y, z);
		if (!(sub(x * y) && z == 0))
			if (!(w == 0 || fabs(w) <= DBL_MIN))
				ck("fma", x, y, z, my_fma(x, y, z), adj(w, F2 && isfinite(z)));
		float wf = fmaf(a, q, r);
		if (!(fabsf(wf) <= FLT_MIN))
			ck("fmaf", a, q, r, my_fmaf(a, q, r), adjf(wf, isfinite(a) && isfinite(q) && isfinite(r)));
		int q1 = 0, q2 = 0;
		double r1 = my_remquo(x, y, &q1), r2 = remquo(x, y, &q2);
		ck("remquo", x, y, 0, r1, adj(r2, 1));
		if (F2 && y != 0)
			ck("quo", x, y, q1, q1 & 7, q2 & 7),
			    ck("quosign", x, y, q1, q1 < 0, q1 && (signbit(x) != signbit(y)));
		double i1, i2;
		r1 = my_modf(x, &i1);
		r2 = modf(x, &i2);
		ck("modf", x, 0, 0, r1, r2);
		ck("modfi", x, 0, 0, i1, i2);
		float j1, j2;
		float g1 = my_modff(a, &j1), g2 = modff(a, &j2);
		ck("modff", a, 0, 0, g1, g2);
		ck("modffi", a, 0, 0, j1, j2);
		if (F) {
			r1 = my_frexp(x, &q1);
			r2 = frexp(x, &q2);
			ck("frexp", x, 0, 0, r1, r2);
			ck("fre", x, 0, 0, q1, q2);
			if (x != 0)
				ck("ilogb", x, 0, 0, my_ilogb(x), ilogb(x));
			int e = (int)(rnd() % 4400) - 2200;
			ck("ldexp", x, e, 0, my_ldexp(x, e),
			   fabs(ldexp(x, e)) < DBL_MIN ? copysign(0, x) : adj(ldexp(x, e), 1));
			long lim = 2147483647;
			double rr = round(x), ri = rint(x);
#define L(f, s)                                                                                                        \
	if (fabs(s) < 0x1p31)                                                                                          \
		ck(#f, x, 0, 0, my_##f(x), (double)(long)(s));                                                         \
	else                                                                                                           \
		my_##f(x);
			L(lround, rr)
			L(lrint, ri) if (fabs(rr) < 0x1p63) ck("ll", x, 0, 0, my_llround(x), (double)llround(x)),
			    ck("llr", x, 0, 0, my_llrint(x), (double)llrint(x));
		}
	}
	printf("%ld results of exact functions compared, %ld differ\n", n, bad);
	return bad != 0;
}
