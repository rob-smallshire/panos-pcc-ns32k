/* Switches with tables, with several tables, with few or far cases, inlined, nested and at the edges of their types */
#include "testio.h"

static int log_;
static void note(int n) { log_ = log_ * 31 + n; }

static int bytes(const unsigned char *ip)
{
	int acc = 0, count = 0;

	for (;;) {
		count++;
		switch (*ip++) {
		case 0x10: acc += *ip++; break;
		case 0x11: acc -= *ip++; break;
		case 0x12: acc *= *ip++; break;
		case 0x13: acc = -acc; break;
		case 0x14: acc ^= 0x55; /* fall through */
		case 0x15: acc++; break;
		case 0x16: if (acc > 0) ip += *ip; else ip++; break;
		case 0x18: return acc * 100 + count;
		case 0x19: { int save = acc; acc = count; count = save; } break;
		case 0x20: case 0x21: case 0x22: case 0x23: acc += ip[-1] & 3; break;
		default: acc += 1000; break;
		}
	}
}
static int negative(int x)
{
	switch (x) {
	case -5: return 1; case -4: return 2; case -3: return 3; case -1: return 4; case 0: return 5; case 1: return 6; case 2: return 7;
	}
	return 0;
}
static int low(int x)
{
	switch (x) {
	case (-2147483647-1): return 1; case -2147483647: return 2; case -2147483646: return 3; case -2147483645: return 4;
	case -2147483644: return 5; case -2147483643: return 6; default: return 9;
	}
}
static int high(unsigned x)
{
	switch (x) {
	case 0xffffffffu: return 1; case 0xfffffffeu: return 2; case 0xfffffffdu: return 3; case 0xfffffffcu: return 4;
	case 0xfffffffbu: return 5; case 0xfffffffau: return 6;
	}
	return 9;
}
static int around(unsigned x)
{
	switch (x) {
	case 0x7ffffffdu: return 1; case 0x7ffffffeu: return 2; case 0x7fffffffu: return 3; case 0x80000000u: return 4;
	case 0x80000001u: return 5; case 0x80000002u: return 6; case 1: return 7; case 0xffffffffu: return 8;
	}
	return 9;
}
static int converted(unsigned x)
{
	switch (x) {
	case -70000: return 1; case 0xffffffffu: return 2; case -2: return 3; case 0xfffffffdu: return 4; case -5: return 5;
	case 3: return 6; case 4: return 7; case 5: return 8; case 0x80000000: return 9; case -6: return 10; case 7: return 11;
	}
	return 0;
}
static int parts(int x)
{
	switch (x) {
	case 1: return 1; case 2: return 2; case 3: return 3; case 4: return 4; case 5: return 5; case 6: return 6;
	case 1000: return 7; case 1001: return 8; case 1002: return 9; case 1003: return 10; case 1005: return 11;
	case 50000: return 12; case -70000: return 13; case -70001: return 14; case 1000000: return 15; case 2000000000: return 16;
	default: x++;
	}
	return x & 0xff;
}
static int far(int x)
{
	switch (x) {
	case 1: return 1; case 10: return 2; case 100: return 3; case 1000: return 4; case 10000: return 5; case 100000: return 6;
	case 1000000: return 7; case 10000000: return 8; case 100000000: return 9; case 1000000000: return 10;
	}
	return 0;
}
static int empty(int x) { switch (x) { default: x += 2; } switch (x) { } return x; }
static int same(int x)
{
	switch (x) { case 3: case 4: case 5: case 6: case 7: case 9: x = 1; break; case 8: x = 2; }
	return x;
}
static int wide(long long x)
{
	switch (x) { case 1: return 1; case 2: return 2; case 3: return 3; case 4: return 4; case 5: return 5; case 0x100000001LL: return 6; }
	return 0;
}
static inline int small(int x)
{
	int r = x;

	switch (x) { case 0: r = 7; break; case 1: r = 5; break; case 2: r += 9; case 3: r++; break; case 4: r = 1; break; case 6: r = 2; }
	return r;
}
enum colour { RED, GREEN, BLUE, CYAN, PINK, GREY = 9 };
static int nested(enum colour a, signed char b, unsigned short c)
{
	int i, r = 0;

	for (i = 0; i < 3; i++) {
		switch (a) {
		case RED: note(1); continue;
		case GREEN:
			switch (b) {
			case -2: r += 1; break; case -1: r += 2; break; case 0: r += 3; break; case 1: r += 4; break;
			case 2: r += 5; goto out; case 3: note(r);
			}
			note(2);
			break;
		case BLUE: r += c; /* fall through */
		case CYAN: note(r); break;
		case PINK:
			do switch (c) { case 1: r++; case 2: r++; case 3: r++; case 4: r++; case 5: r++; case 6: r++; } while (--c);
			c = 6;
			break;
		case GREY: return -1;
		}
		r = r * 3 + i;
	}
out:
	return r;
}
static double real(int x, double d)
{
	double e = d * 2;

	switch (x) {
	case 0: e += d; break; case 1: e -= 1; break; case 2: d = e; break; case 3: e = d + x; break; case 4: e = 0; break;
	case 5: d++; e = d; break; case 7: return d;
	}
	return e + d;
}

int main(void)
{
	static const unsigned char program[] = { 0x10, 5, 0x12, 7, 0x14, 0x20, 0x23, 0x11, 9, 0x99, 0x16, 2, 0x13, 0x17, 0x19, 0, 0x0f, 0x24, 0xff, 0x18 };
	static const int numbers[] = { 0, 1, 10, 100, 1000, 10000, 100000, 1000000, 10000000, 100000000, 1000000000, 999, 1001, 1002, 1003, 1004,
		1005, 1006, 50000, 49999, -70000, -70001, -70002, 2000000000, 2147483647, -2147483647-1, -1 };
	int i, j;

	show("bytes", bytes(program));
	for (i = -8; i < 12; i++) {
		show("negative", negative(i)); show("low", low((int)(0x80000000u + i))); show("low", low(i)); show("high", high(i));
		show("around", around(0x80000000u + i)); show("around", around(i)); show("parts", parts(i)); show("converted", converted(i));
		show("empty", empty(i)); show("same", same(i)); show("wide", wide(i)); show("wide", wide(0x100000000LL + i));
		show("small", small(i) * 100 + small(3)); show("real", (int)(real(i, 2.5) * 10));
	}
	show("low", low(2147483647)); show("converted", converted(0x80000000u) * 100 + converted(-70000)); show("high", high(5));
	for (i = 0; i < sizeof numbers / sizeof numbers[0]; i++) { show("parts", parts(numbers[i])); show("far", far(numbers[i])); }
	for (i = 0; i < 10; i++)
		for (j = -3; j < 5; j++)
			show("nested", nested(i, j, j + 4));
	show("log", log_);
	return 0;
}
