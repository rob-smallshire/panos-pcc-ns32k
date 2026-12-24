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

/* 32 by 32 bits, giving 64 */
static ull mul32(word a, word b)
{
	union pair r;
	word al = a & 0xffff, ah = a >> 16, bl = b & 0xffff, bh = b >> 16;
	word low = al * bl, m1 = ah * bl, m2 = al * bh, mid;

	mid = (low >> 16) + (m1 & 0xffff) + (m2 & 0xffff);
	r.w[0] = (mid << 16) | (low & 0xffff);
	r.w[1] = ah * bh + (m1 >> 16) + (m2 >> 16) + (mid >> 16);
	return r.v;
}

ll __muldi3(ll a, ll b)
{
	union pair x, y, r;

	x.v = a;
	y.v = b;
	r.v = mul32(x.w[0], y.w[0]);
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

/* Shift and subtract, a bit at a time */
static ull divide(ull a, ull b, ull *remainder)
{
	union pair q, r, d;
	int i;

	q.v = a;
	d.v = b;
	if (q.w[1] == 0 && d.w[1] == 0) {
		*remainder = q.w[0] % d.w[0];
		return q.w[0] / d.w[0];
	}
	r.v = 0;
	for (i = 0; i < 64; i++) {
		word carry = r.w[1] >> 31;

		r.w[1] = (r.w[1] << 1) | (r.w[0] >> 31);
		r.w[0] = (r.w[0] << 1) | (q.w[1] >> 31);
		q.w[1] = (q.w[1] << 1) | (q.w[0] >> 31);
		q.w[0] <<= 1;
		if (carry || r.v >= d.v) {
			r.v -= d.v;
			q.w[0] |= 1;
		}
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
