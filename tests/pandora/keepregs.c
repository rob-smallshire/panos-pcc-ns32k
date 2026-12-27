/* Variables that must survive calls: of functions that keep registers, and of one that changes them all */
#include "testio.h"

static int depth;
static int step(int n) { depth++; return n * 3 + 1; }
static int (*volatile through)(int) = step;

static int trusting(const unsigned char *p, int n)
{
	int a = n, b = n * 2, c = n ^ 5, d = 7;

	while (*p) {
		a += through(*p++);
		b ^= through(a);
		c -= through(b) + d;
		d = through(c) & 0xff;
	}
	return a * 3 + b * 5 + c * 7 + d;
}
static int hostile(const unsigned char *p, int n)
{
	int a = n, b = n * 2, c = n ^ 5, d = 7;

	while (*p) {
		a += through(*p++);
		clobber();
		b ^= a + d;
		c -= b;
		clobber();
		d = c & 0xff;
	}
	return a * 3 + b * 5 + c * 7 + d;
}
static int saver(int n) { clobber(); return n + 1; }
static int (*volatile savers)(int) = saver;
static int nest(int n, int a, int b, int c, int d)
{
	int e = a + b, f = c * d;

	if (n == 0)
		return savers(a) + savers(f);
	return nest(n - 1, b, c, d, a) + savers(e) * 2 + a - b * 3 + c * 5 - d + f;
}
static long long pairs(long long a, long long b, int n)
{
	long long c = a - b;

	while (n--) {
		a += savers(n);
		b = b * 3 + savers((int)a);
		c ^= a + b;
	}
	return a + b + c;
}
static double reals(double a, float b, int n)
{
	double s = 0;

	while (n--) {
		s += a * savers(n) - b;
		b += 1;
		if (n == 2)
			clobber();
	}
	return s;
}
static int room(int n, int a, int b, int c)
{
	int i, s = 0;
	char v[n];

	for (i = 0; i < n; i++)
		v[i] = (char)savers(i + a);
	for (i = 0; i < n; i++)
		s = s * 3 + v[i] + through(b) - c;
	return s + a + b + c;
}
static int around(int a, int b, int c, int d)
{
	int e = a * b, s = room(a, b, c, d);

	return s + room(b, c, d, e) + a * 2 + b * 3 + c * 5 + d * 7 + e;
}
struct point { int x, y, z; };
static struct point move(struct point p, int n) { p.x += savers(n); p.y -= n; p.z ^= n; return p; }
static int path(int n)
{
	struct point p = { 1, 2, 3 };
	int i, s = 0;

	for (i = 0; i < n; i++) {
		p = move(p, s);
		s += p.x - p.y + p.z;
	}
	return s;
}
static int choose(int n)
{
	int i, s = n, last = -1;

	for (i = 0; i < n; i++)
		switch (i % 7) {
		case 0: s += through(i); break;
		case 1: s ^= savers(s); break;
		case 2: last = s; /* fall through */
		case 3: s -= last; break;
		case 4: clobber(); s++; break;
		case 5: if (s & 1) continue; s += i; break;
		default: s = s * 3 + last;
		}
	return s + last;
}

int main(void)
{
	static const unsigned char text[] = "Registers of a caller";
	int i, a = 11, b = 22, c = 33, d = 44, e = 55;

	for (i = 0; i < 5; i++) {
		show("trusting", trusting(text + i, i));
		show("hostile", hostile(text + i, i));
		show("nest", nest(i, a, b, c, d));
		show("pairs", (int)pairs(i * 1000000007LL, b, i) ^ (int)(pairs(a, i, 9) >> 32));
		show("reals", (int)reals(i + 0.5, 1.25f, i + 2));
		show("around", around(i + 1, i + 2, c, d));
		show("path", path(i + 3));
		show("choose", choose(i * 9));
		show("own", a + b * 2 + c * 4 + d * 8 + e * 16);
		a += i, b -= i, c ^= i, d++, e--;
	}
	show("depth", depth);
	return 0;
}
