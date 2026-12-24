/* 64-bit integers */
#include "testio.h"

typedef long long ll;
typedef unsigned long long ull;
static const int parts[] = { 0, 1, -1, 5, 0x7fffffff, (-0x7fffffff-1), 0x12345678, -70000 };
#define N 8
static ll table[2] = { 0x123456789abcdefLL, -2 };
struct s { int i; ll v; } gs = { 3, -5000000000LL };
static unsigned sum;
static void mix(ull v)
{
	sum = ((sum << 5) | (sum >> 27)) ^ (unsigned)v;
	sum = (sum * 33) ^ (unsigned)(v >> 32);
}
static ll twice(int before, ll v, int after) { return v + v + before - after; }
static void set(ll *p, ll v) { *p = v; }

int main(void)
{
	int i, j, k, l;

	for (i = 0; i < N; i++) for (j = 0; j < N; j++) {
		ll a = ((ull)(unsigned)parts[i] << 32) | (unsigned)parts[j];
		ull ua = a;
		mix(-a); mix(~a); mix(!a); mix(a++); mix(--a); mix((int)a);
		mix((short)a); mix((unsigned char)a); mix(a ? 1 : 2);
		for (k = 0; k < 64; k += 9) { mix(a << k); mix(a >> k); mix(ua >> k); }
		for (k = 0; k < N; k++) for (l = 0; l < N; l += 3) {
			ll b = ((ull)(unsigned)parts[k] << 32) | (unsigned)parts[l], c;
			ull ub = b;
			mix(a + b); mix(a - b); mix(a * b);
			mix(a & b); mix(a | b); mix(a ^ b);
			c = a; c += b; mix(c); c -= 7; mix(c); c ^= a; mix(c);
			mix((a < b) | (a <= b) << 1 | (a > b) << 2 | (a >= b) << 3 | (a == b) << 4 | (a != b) << 5);
			mix((ua < ub) | (ua <= ub) << 1 | (ua > ub) << 2 | (ua >= ub) << 3);
			if (((i + j + k) & 3) == 0 && b != 0 && b != -1) {
				mix(a / b); mix(a % b); mix(ua / ub); mix(ua % ub);
			}
		}
	}
	show("sum", sum);
	mix(table[0]); mix(table[1]); mix(gs.v); mix(gs.i); mix(sizeof(struct s) > 8);
	i = -3; j = 4;
	mix((ll)i * j); mix((unsigned)i + 1ULL); mix(twice(1, table[0], 2));
	set(&table[1], table[0] + i); mix(table[1]); mix(table[j - 3]);
	{ ll *p = table; mix(*p++); mix(*p); p[-1] = 9; mix(table[0]); }
	show("sum", sum);
	return 0;
}
