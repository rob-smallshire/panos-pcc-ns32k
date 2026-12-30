/* Bitfields, small inline functions that give _Bool, and arguments used once */
#include "testio.h"

typedef unsigned int word;
struct flags {
	word a : 1, b : 1, c : 1, used : 29;
	word low : 24, high : 8;
	signed int s8 : 8;
	word u16 : 16, top : 8;
	int sign : 3, rest : 29;
} box = { 1, 0, 1, 12345, 0x123456, 0xfe, -5, 0xabcd, 0x81, -2, 77 };
int calls;

static inline _Bool is_small(word x) { return (x & 1) == 1; }
static inline _Bool is_name(word x) { return (x & 7) == 2; }
static inline _Bool is_object(word x) { return !is_small(x) && !is_name(x); }
static inline int choose(_Bool q) { return q ? 1 : 0; }
word next(word x) { calls++; return x * 5 + 3; }
_Bool as_bool(struct flags *f, int which) { return which == 0 ? f->a : which == 1 ? f->b : f->c; }
_Bool from_int(int x) { _Bool r = x & 8; return r; }
_Bool from_double(double d) { return d; }
_Bool from_long(long long x) { return x; }

static void put_rule(struct flags *f, word low, unsigned char high, int s8)
{
	f->high = high;
	f->low = low;
	f->s8 = s8;
	f->u16 = low;
	f->top = high + 1;
}

/* used once, once after a call, and in a loop */
static word arguments(word x, word y, word z, word n, unsigned char b, short h)
{
	word sum = x;

	while (sum < 1000)
		sum += next(n) + z;
	return sum + y * 3 + b - h;
}

/* changed, and its address taken */
static word changed(word x, word y)
{
	word *p = &y;

	x += 2;
	*p += x;
	return x * y;
}

/* a value used once, with a store and a call between */
static word order(struct flags *f)
{
	word before = f->used, after;

	f->used = before + 1;
	after = f->used;
	calls = 5;
	after = next(after);
	before = calls + after;
	return before * 100 + calls;
}

int main(void)
{
	word x;
	int i;

	for (x = 0; x < 9; x++) {
		show("small", is_small(x));
		show("kinds", is_name(x) + is_object(x) * 2 + choose(is_small(x)) * 4 + (is_small(x) == 0) * 8 + (is_name(x) != 1) * 16);
		if (is_small(x) && box.a)
			show("both", x);
		if (!is_name(x) || !box.c)
			show("either", x);
	}
	for (i = 0; i < 3; i++)
		show("bool", as_bool(&box, i));
	show("int", from_int(8) * 100 + from_int(7) * 10 + from_int(-1));
	show("wide", from_double(0.25) * 100 + from_double(0.0) * 10 + from_long(1LL << 40));
	for (i = 0; i < 3; i++) {
		show("used", box.used);
		show("low", box.low);
		show("high", box.high);
		show("s8", box.s8);
		show("u16", box.u16);
		show("top", box.top);
		show("sign", box.sign);
		show("tests", (box.s8 == -5) + (box.high == 0xfe) * 2 + (box.used == 12345) * 4 + (box.sign == -2) * 8 + (box.low > 5) * 16);
		put_rule(&box, 0xfedcba98 >> i, 0x7f + i, -128 + i * 100);
		box.high += 3;
		show("value", box.high = 300 + i);
		show("signed value", box.s8 = 200 + i);
		box.sign = i + 2;
		show("order", order(&box));
	}
	show("arguments", arguments(1, 2, 3, 4, 255, -7));
	show("changed", changed(3, 4));
	show("calls", calls);
	return 0;
}
