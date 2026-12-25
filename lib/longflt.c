/*
 * Conversions between 64-bit integers and floating point, for PCC. They use shifts of 64-bit numbers,
 * so they can't be in the same file as those.
 */
typedef unsigned int word;
typedef long long ll;
typedef unsigned long long ull;

union pair {
	ull v;
	word w[2];		/* low half first */
};

#define TWO32 4294967296.0

double __floatundidf(ull v)
{
	union pair p;

	p.v = v;
	return p.w[1] * TWO32 + p.w[0];		/* only the sum is rounded */
}

double __floatdidf(ll v)
{
	union pair p;

	p.v = v;
	return (int)p.w[1] * TWO32 + p.w[0];
}

/* Going through double must not round twice, so mark what is below its last bit */
float __floatundisf(ull v)
{
	if ((v >> 53) != 0 && (v & 0x7ff) != 0)
		v = (v & ~0x7ffULL) | 0x800;
	return (float)__floatundidf(v);
}

float __floatdisf(ll v)
{
	return v < 0 ? -__floatundisf(-(ull)v) : __floatundisf(v);
}

ull __fixunsdfdi(double d)
{
	union pair p;

	p.w[1] = (word)(d / TWO32);
	p.w[0] = (word)(d - p.w[1] * TWO32);
	return p.v;
}

ll __fixdfdi(double d)
{
	return d < 0 ? -(ll)__fixunsdfdi(-d) : (ll)__fixunsdfdi(d);
}

ull __fixunssfdi(float f) { return __fixunsdfdi(f); }
ll __fixsfdi(float f) { return __fixdfdi(f); }
