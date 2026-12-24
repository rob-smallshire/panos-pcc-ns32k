/* Floating point, 64-bit helpers and the library's printf */
int printf(const char *, ...);
double sqrt(double);
typedef long long ll;

static float third = 1.0f / 3; static double table[3] = { 1.5, -2.25, 1e10 }; volatile double vd = 7.75; volatile float vf = -2.5f; volatile unsigned big = 4000000000u; volatile int neg = -7;
static double poly(double x, float y, int n) { return x * x + y * n - x / y; }
static float half(float x) { return x / 2; }
static int cmp(double a, double b) { return (a < b) | (a <= b) << 1 | (a > b) << 2 | (a >= b) << 3 | (a == b) << 4 | (a != b) << 5; }
static double sum(int n, double *p) { double s = 0; while (n--) s += *p++; return s; }

int main(void)
{
	double d = vd; float f = vf; int i; unsigned u; double r[4];

	printf("poly %f %f\n", poly(d, f, 3), poly(1.0, half(3.0f), -2));
	printf("mixed %f %f %f\n", d + f, f * neg, -d / 3);
	printf("int %d %d %d %d\n", (int)d, (int)f, (int)(d * -100), (int)(char)d);
	u = (unsigned)(double)big; printf("unsigned %x %f %f\n", u, (double)big, (float)5u);
	printf("cmp %d %d %d\n", cmp(1, 2), cmp(2, 1), cmp(d, d));
	printf("sum %f third %f\n", sum(2, table) + table[2], third);
	for (i = 0; i < 4; i++) r[i] = i * 1.25; d = 0; for (i = 3; i >= 0; i--) d = d * 2 + r[i]; printf("loop %f sqrt %f\n", d, sqrt(2.0));
	f = 1; for (i = 0; i < 5; i++) f *= 1.5f; f++; f -= 0.25; printf("float %f %s\n", f, f > 8 ? "big" : "small"); printf("not %d %d\n", !d, d && f);
	{ ll x = 123456789012LL; printf("ll %d %d %d\n", (int)(x / 1000003), (int)(x % 1000), (int)((x * 7) >> 20)); }
	return 0;
}
