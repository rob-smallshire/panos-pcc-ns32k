/* Every integer operator on every integer type, for awkward values */
#include "testio.h"

static const int values[] = {
	0, 1, -1, 7, 8, -8, -9, 100, 127, 128, 129, 255, 256, 32767, 32768,
	65535, 65536, 0x12345678, 0x7fffffff, (-0x7fffffff-1), -1000000
};
#define N ((int)(sizeof(values)/sizeof(values[0])))

static unsigned sum;
static void mix(unsigned v) { sum = ((sum << 5) | (sum >> 27)) ^ v; sum += 0x9e3779b9u; }

#define TEST(name, T) \
static void name(void) \
{ \
	int i, j; \
	static T ga, gb; \
	sum = 0; \
	for (i = 0; i < N; i++) { \
		T a = (T)values[i], u = a; \
		mix(-a); mix(~a); mix(!a); mix((int)a); \
		mix(a++); mix(a--); mix(++a); mix(--a); \
		mix(a << 3); mix(a >> 3); mix(a + 5); mix(a - 8); mix(a * 10); \
		mix(a / 7); mix(a % 7); mix(a & 0xf0); mix(a | 0x0f); mix(a ^ 0x55); \
		u += 3; mix(u); u -= 100; mix(u); u <<= 2; mix(u); u >>= 1; mix(u); \
		mix((signed char)a); mix((unsigned char)a); mix((short)a); \
		mix((unsigned short)a); mix((unsigned)a); \
		for (j = 0; j < N; j++) { \
			T b = (T)values[j]; \
			int s = values[j] & 7; \
			ga = a; gb = b; \
			mix(a + b); mix(a - b); mix(a * b); \
			mix(a & b); mix(a | b); mix(a ^ b); \
			mix(a << s); mix(a >> s); \
			if (b != 0 && (b != (T)-1 || (T)-1 > 0)) { \
				mix(a / b); mix(a % b); mix(ga / gb); \
				u = a; u /= b; mix(u); u = a; u %= b; mix(u); \
			} \
			mix(a == b); mix(a != b); mix(a < b); mix(a <= b); \
			mix(a > b); mix(a >= b); mix(a && b); mix(a || b); \
			if (a < b) mix(1); if (a <= b) mix(2); if (a > b) mix(3); \
			if (a >= b) mix(4); if (ga == gb) mix(5); if (ga != gb) mix(6); \
			ga += b; mix(ga); ga -= gb; mix(ga); ga *= b; mix(ga); \
			ga &= b; mix(ga); ga |= gb; mix(ga); ga ^= b; mix(ga); \
			mix(a < b ? a : b); \
		} \
	} \
	show(#T, sum); \
}
typedef signed char schar;
typedef unsigned char uchar;
typedef unsigned short ushort;
typedef unsigned int uint;
TEST(t_schar, schar)
TEST(t_uchar, uchar)
TEST(t_short, short)
TEST(t_ushort, ushort)
TEST(t_int, int)
TEST(t_uint, uint)

int main(void)
{
	char c = (char)200;

	show("char", c);
	t_schar(); t_uchar(); t_short(); t_ushort(); t_int(); t_uint();
	return 0;
}
