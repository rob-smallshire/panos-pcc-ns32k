/* The functions of math.h, over the numbers that programs give them most */
#include "bench.h"
#include <math.h>
static double none(double x) { return x; }
static double power(double x) { return pow(x, 2.7); }
#define N 300
static void run(const char *name, double (*f)(double), double from, double to)
{
	double x = from, step = (to - from) / N, sum = 0;
	int i;

	START
	for (i = 0; i < N; i++) {
		sum += f(x);
		x += step;
	}
	REPORT(name, N, sum * 1000)
}
#define RUN(f, from, to) run(#f, f, from, to);
int main(void)
{
	RUN(none, 0, 1)
	RUN(sqrt, 1, 100)
	RUN(sin, 0.01, 6.2)
	RUN(cos, 0.01, 6.2)
	RUN(tan, 0.01, 1.5)
	RUN(asin, 0.01, 0.99)
	RUN(acos, 0.01, 0.99)
	RUN(atan, 0.01, 5)
	RUN(sinh, 0.1, 5)
	RUN(cosh, 0.1, 5)
	RUN(tanh, 0.1, 3)
	RUN(exp, 0.1, 20)
	RUN(log, 0.5, 100)
	RUN(log10, 2, 100)
	RUN(power, 1, 10)
	return 0;
}
