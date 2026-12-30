/* Small static functions, which PCC puts in the place of their calls */
#include "testio.h"

struct pair { int a, b; };
struct list { struct list *next; int value; };

static int later(int), latertoo(int, int);
static int calls;
static int next(void) { return ++calls; }
static int square(int x) { return x * x; }
static int larger(int a, int b) { if (a > b) return a; return b; }
static int changes(int x) { x += 3; x *= 2; return x; }
static void store(int *p, int v) { *p = v; }
static void swap(int *a, int *b) { int t = *a; *a = *b; *b = t; }
static unsigned char narrow(int x) { return x; }
static short halves(unsigned char a, signed char b) { return a + b; }
static double half(double d) { return d / 2; }
static long long wide(int x) { return (long long)x * 1048576; }
static int length(struct list *l) { int n = 0; while (l) { n++; l = l->next; } return n; }
static struct pair make(int a, int b) { struct pair p; p.a = a; p.b = b; return p; }
static int total(struct pair p) { return p.a + p.b; }
static int address(int x) { int *p = &x; *p += 5; return x; }
static int factorial(int n) { return n < 2 ? 1 : n * factorial(n - 1); }
static int odd(int);
static int even(int n) { return n == 0 ? 1 : odd(n - 1); }
static int odd(int n) { return n == 0 ? 0 : even(n - 1); }
static int counter(void) { static int n = 10; return n++; }
static int names(int which) { const char *s = "a \"brace\" {"; return s[which] == '{'; }
static int unused(int x) { return x + 1; }
static int apply(int (*f)(int), int x) { return f(x); }
static int nothing() { return 77; }
static int (*table[])(int) = { square, changes, later };

int before(int x) { return later(x) + latertoo(x, 2); }

static int later(int x) { return x * 10; }
static int latertoo(int x, int y) { return x * 100 + y; }

int main(void)
{
	struct list l[3];
	struct pair p;
	int a = 3, b = 4, i;

	i = next();
	show("next", i * 10 + next());
	show("once", square(next()));
	show("larger", larger(a, b) * larger(b - 9, a - 9));
	show("nested", larger(square(a), larger(square(b), changes(b))));
	show("changes", changes(a) * 100 + a);
	store(&a, 50);
	swap(&a, &b);
	show("swapped", a * 1000 + b);
	show("narrow", narrow(0x1ff) + narrow(-1) * 1000);
	show("halves", halves(200, -100) + halves(300, 200));
	show("half", (int)(half(7) * 100));
	show("wide", (int)(wide(-5000) >> 10));
	for (i = 0; i < 3; i++) {
		l[i].next = i ? &l[i - 1] : 0;
		show("length", length(&l[i]) + length(0));
	}
	p = make(5, 6);
	show("pair", total(p) * 100 + total(make(a, 1)));
	show("address", address(a) + a);
	show("factorial", factorial(7));
	show("even", even(10) * 10 + even(7));
	i = counter();
	show("counter", i * 100 + counter());
	show("names", names(10) * 10 + names(0));
	for (i = 0; i < 3; i++)
		show("table", table[i](i + 2) + apply(table[i], 6));
	show("applied", apply(factorial, 5));
	show("nothing", nothing());
	show("before", before(4));
	return 0;
}
