/* Inline functions, in the places where their code might be put wrongly */
#include "testio.h"

struct pair { int a, b; };
static int calls;

static inline _Bool odd(int x) { return (x & 1) != 0; }
static inline int twice(int x) { return x + x; }
static inline int count(int x) { calls++; return x; }
static inline signed char narrow(int x) { return x; }
static inline unsigned short half(unsigned x) { return x; }
static inline int absolute(int x) { if (x < 0) return -x; return x; }
static inline int sum(int n) { int s = 0; while (n > 0) { s += n; n--; } return s; }
static inline int nested(int x) { return twice(absolute(x)) + sum(3); }
static inline void add(struct pair *p, int x) { p->a += x; p->b -= x; }
static inline struct pair make(int a, int b) { struct pair p; p.a = a; p.b = b; return p; }
static inline int modify(int x) { x += 5; x *= 2; return x; }
static inline double scale(double x, int n) { return x * n; }
static inline float single(float x) { return x / 2; }
static inline long long wide(long long x, int n) { return (x << n) + 1; }
static inline int recursive(int n) { return n < 2 ? 1 : n * recursive(n - 1); }
static inline int local_array(int x) { int a[4], i; for (i = 0; i < 4; i++) a[i] = x * i; return a[3]; }
static inline int address(int x) { int *p = &x; *p += 1; return x; }
static inline int keeps(void) { static int kept = 10; return ++kept; }
static inline int choose(int x) { switch (x) { case 1: return 11; case 2: return 22; default: return 33; } }
static inline const char *name(int x) { return x ? "yes" : "no"; }
static inline int jump(int x) { again: if (x > 10) { x -= 7; goto again; } return x; }
static inline int parts(struct pair p) { return p.a * 10 + p.b; }
static inline int ordinary(int x) { return x - 1; }
extern inline int visible(int x) { return x ^ 3; }
int (*pointer)(int) = ordinary;

int main(void)
{
	struct pair p = { 1, 2 };
	int i, x = 5, y = -6;

	show("condition", odd(x) ? 1 : 2);
	show("and or", (odd(x) && odd(y)) * 10 + (odd(y) || odd(x)));
	show("not", !odd(x) * 10 + !odd(y));
	show("short circuit", (odd(y) && count(1)) + (odd(x) || count(1))); show("not called", calls);
	show("arguments", twice(twice(x)) + twice(x) * twice(y));
	show("order", count(1) - count(2) * count(3)); show("calls", calls);
	show("side effect", twice(x++)); show("after", x);
	show("narrow", narrow(200) + half(70000));
	show("branches", absolute(x) * 100 + absolute(y));
	show("loop", sum(10));
	show("nested", nested(-4));
	add(&p, 7); show("pointer", p.a * 100 + p.b);
	p = make(3, 4); show("structure", p.a * 100 + p.b + make(5, 6).b * 1000);
	show("modified argument", modify(x) * 100 + 5);
	show("double", (int)(scale(1.5, 7) * 100));
	show("float", (int)(single(9) * 100));
	show("long long", (int)(wide(3LL, 33) >> 31) + (int)wide(4, 2));
	show("recursive", recursive(6));
	show("array", local_array(x));
	show("address", address(x) * 100 + x);
	i = keeps(); show("static", i * 100 + keeps());
	show("switch", choose(1) + choose(2) * 100 + choose(3) * 10000);
	show("string", name(1)[0] * 256 + name(0)[0]);
	show("goto", jump(40));
	show("structure argument", parts(p));
	show("through a pointer", pointer(8) + ordinary(3) * 100);
	show("extern", visible(9));
	for (i = 0; odd(i) || i < 6; i++)
		if (odd(i)) continue; else calls += twice(i);
	show("in a loop", calls);
	while (absolute(y) > 2) y++;
	show("in while", y);
	do x = twice(x); while (x < 100 && !odd(x));
	show("in do", x);
	show("index", "abcdef"[twice(1) + odd(3)]);
	x = 1; x += twice(x); x = (x = 2, twice(x)) + 1;
	show("comma", x);
	(void)twice(count(1)); show("ignored", calls);
	return 0;
}
