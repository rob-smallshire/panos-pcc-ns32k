/*
 * 64-bit arithmetic that the NS32016 can't do in a few instructions.
 * PCC calls these functions; the names are those of gcc's library.
 */
typedef unsigned int word;
typedef long long ll;
typedef unsigned long long ull;

union pair {
	ull v;
	word w[2];		/* low half first */
};

ll __muldi3(ll a, ll b)
{
	union pair x, y, r;

	x.v = a;
	y.v = b;
	r.v = (ull)x.w[0] * y.w[0];		/* one instruction, meid */
	r.w[1] += x.w[0] * y.w[1] + x.w[1] * y.w[0];
	return r.v;
}

ll __ashldi3(ll a, int n)
{
	union pair r;

	r.v = a;
	if (n >= 32) {
		r.w[1] = r.w[0] << (n - 32);
		r.w[0] = 0;
	} else if (n > 0) {
		r.w[1] = (r.w[1] << n) | (r.w[0] >> (32 - n));
		r.w[0] <<= n;
	}
	return r.v;
}

ull __lshrdi3(ull a, int n)
{
	union pair r;

	r.v = a;
	if (n >= 32) {
		r.w[0] = r.w[1] >> (n - 32);
		r.w[1] = 0;
	} else if (n > 0) {
		r.w[0] = (r.w[0] >> n) | (r.w[1] << (32 - n));
		r.w[1] >>= n;
	}
	return r.v;
}

ll __ashrdi3(ll a, int n)
{
	union pair r;
	int high;

	r.v = a;
	high = (int)r.w[1];
	if (n >= 32) {
		r.w[0] = (word)(high >> (n - 32));
		r.w[1] = (word)(high >> 31);
	} else if (n > 0) {
		r.w[0] = (r.w[0] >> n) | (r.w[1] << (32 - n));
		r.w[1] = (word)(high >> n);
	}
	return r.v;
}

/* Divide HIGH and LOW by BY, which must be more than HIGH. All of them are variables of 32 bits. */
#ifdef __ns32k__
#define DIVIDE(high, low, by, quotient, rest) \
	__asm__("movd %2,r0\n	movd %3,r1\n	deid %4,r0\n	movd r1,%0\n	movd r0,%1" \
	    : "=m" (quotient), "=m" (rest) : "m" (low), "m" (high), "m" (by) : "r0", "r1")
#else
#define DIVIDE(high, low, by, quotient, rest) { \
	ull all_ = (ull)(high) << 32 | (low); \
	quotient = (word)(all_ / (by)); \
	rest = (word)(all_ % (by)); }
#endif

static ull divide(ull a, ull b, ull *remainder)
{
	union pair n, d, q, r;
	word top, high, low, rest;
	int shift;

	n.v = a;
	d.v = b;
	r.w[1] = q.w[1] = 0;
	if (d.w[1] == 0) {
		low = d.w[0];
		high = n.w[1];
		if (high == 0) {
			*remainder = n.w[0] % low;
			return n.w[0] / low;
		}
		if (high >= low) {
			q.w[1] = high / low;
			high %= low;
		}
		top = n.w[0];
		DIVIDE(high, top, low, rest, shift);
		q.w[0] = rest;
		r.w[0] = shift;
		*remainder = r.v;
		return q.v;
	}
	/* The quotient has 32 bits. Divide half the number by the first 32 bits of the divisor: that is right, or one too much */
	for (shift = 0, top = d.w[1]; !(top & 0x80000000); shift++)
		top <<= 1;
	if (shift)
		top |= d.w[0] >> (32 - shift);
	high = n.w[1] >> 1;
	low = n.w[1] << 31 | n.w[0] >> 1;
	DIVIDE(high, low, top, rest, high);
	rest >>= 31 - shift;
	if (rest)
		rest--;
	q.w[0] = rest;
	r.v = (ull)rest * d.w[0];
	r.w[1] += rest * d.w[1];
	r.v = n.v - r.v;
	if (r.v >= d.v) {
		r.v -= d.v;
		q.w[0]++;
	}
	*remainder = r.v;
	return q.v;
}

ull __udivdi3(ull a, ull b)
{
	ull r;

	return divide(a, b, &r);
}

ull __umoddi3(ull a, ull b)
{
	ull r;

	divide(a, b, &r);
	return r;
}

ll __divdi3(ll a, ll b)
{
	ull r, q = divide(a < 0 ? -a : a, b < 0 ? -b : b, &r);

	return (a < 0) != (b < 0) ? -q : q;
}

ll __moddi3(ll a, ll b)
{
	ull r;

	divide(a < 0 ? -a : a, b < 0 ? -b : b, &r);
	return a < 0 ? -r : r;
}
