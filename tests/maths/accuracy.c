/* Print arguments and results of the other functions, for accuracy.py, with the FPU's traps on, as on the NS32081, if
 * this is an ARM. */
#define my_acos ansi_acos
#define my_asin ansi_asin
#define my_atan ansi_atan
#define my_atan2 ansi_atan2
#define my_ceil ansi_ceil
#define my_cos ansi_cos
#define my_cosh ansi_cosh
#define my_exp ansi_exp
#define my_fabs ansi_fabs
#define my_floor ansi_floor
#define my_log ansi_log
#define my_log10 ansi_log10
#define my_pow ansi_pow
#define my_sin ansi_sin
#define my_sinh ansi_sinh
#define my_sqrt ansi_sqrt
#define my_tan ansi_tan
#define my_tanh ansi_tanh
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <unistd.h>
#include <fenv.h>
#include <signal.h>
typedef unsigned long long u;
static u s = 1234567;
static u rnd(void) {
	s ^= s << 13;
	s ^= s >> 7;
	s ^= s << 17;
	return s * 2685821657736338717ULL;
}
static u h(double d) {
	u x;
	memcpy(&x, &d, 8);
	return x;
}
static double U(void) { return (rnd() >> 11) * 0x1p-53; }
#define F1(X)                                                                                                          \
	X(sin)                                                                                                         \
	X(cos) X(tan) X(asin) X(acos) X(atan) X(sinh) X(cosh) X(tanh) X(exp) X(exp2) X(expm1) X(log) X(log2) X(log10)  \
	    X(log1p) X(cbrt) X(asinh) X(acosh) X(atanh) X(erf) X(erfc) X(lgamma) X(tgamma)
#define F2(X) X(pow) X(atan2) X(hypot)
#define P(n) double my_##n(double);
#define Q(n) double my_##n(double, double);
F1(P)
F2(Q)
#define E(n) {#n, my_##n, 0},
#define G(n) {#n, 0, my_##n},
    static struct {
	const char *n;
	double (*f)(double);
	double (*g)(double, double);
} T[] = {F1(E) F2(G)};
static const char *cur;
static double cx, cy;
static void tr(int g) {
	printf("TRAP %s %a %a\n", cur, cx, cy);
	fflush(stdout);
	_exit(1);
}
static double gen(const char *n, double lim) {
	double x;
	switch (rnd() % 4) {
	case 0:
		x = (2 * U() - 1) * lim;
		break;
	case 1:
		x = ldexp(1 + U(), (int)(rnd() % 40) - 30);
		break;
	case 2:
		x = (2 * U() - 1) * (lim < 4 ? lim : 4);
		break;
	default:
		x = ((int)(rnd() % 81) - 40) / 4.0;
	}
	if (!strcmp(n, "big"))
		x = ldexp(1 + U(), (int)(rnd() % 2000) - 1000) * (rnd() & 1 ? 1 : -1);
	return x;
}

int main(int c, char **v) {
	int N = atoi(v[1]);
	signal(SIGILL, tr);
	signal(SIGFPE, tr);

#ifdef __aarch64__
	unsigned long long fp;
	__asm__("mrs %0,fpcr" : "=r"(fp));
	fp |= (7 << 8) | (1 << 24);
	__asm__("msr fpcr,%0" ::"r"(fp));
#endif

	for (int i = 0; i < sizeof T / sizeof *T; i++)
		for (int k = 0; k < N; k++) {
			const char *n = T[i].n;
			double lim = 100, x, y = 0;
			if (!strcmp(n, "asin") || !strcmp(n, "acos") || !strcmp(n, "atanh"))
				lim = 1;
			if (strstr(n, "exp") || strstr(n, "sinh") || strstr(n, "cosh"))
				lim = 700;
			if (!strcmp(n, "tgamma"))
				lim = 170;
			if (!strncmp(n, "erf", 3))
				lim = 26;
			x = gen(n, lim);
			if (!strcmp(n, "sin") || !strcmp(n, "cos") || !strcmp(n, "tan") || T[i].g ||
			    strstr("log log2 log10 cbrt asinh atan acosh", n))
				if (k & 1)
					x = gen("big", 0);
			if (T[i].g) {
				y = gen(k & 1 ? "big" : n, lim);
				if (!strcmp(n, "pow")) {
					x = fabs(x);
					if (k % 4 == 1)
						y = (2 * U() - 1) * 700 / log2(x);
					if (k % 4 == 3)
						x = 1 + (U() - .5) * 1e-3, y = (2 * U() - 1) * 1e5;
					if (k % 4 == 0)
						x = (int)(U() * 20) + 1, y = (int)(U() * 12);
				}
				if (!strcmp(n, "hypot"))
					y = x * U() * 4;
			}
			cur = n;
			cx = x;
			cy = y;
			double r = T[i].g ? T[i].g(x, y) : T[i].f(x);
			if (isnan(r) || fabs(r) >= 1.79e308 || fabs(r) < 2.3e-308)
				continue;
			printf("%s %016llx %016llx %016llx\n", n, h(x), h(y), h(r));
		}
}
