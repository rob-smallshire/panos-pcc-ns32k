/* Between 64-bit integers and floating point */
#include "testio.h"
typedef long long ll; typedef unsigned long long ull;
static ll v[] = { 0, 1, -1, 123456789012345LL, -9007199254740993LL, 0x7fffffffffffffffLL, -0x7fffffffffffffffLL, 0x100000001LL, 0x20000040000001LL, 0xffffffffLL };
int main(void)
{
	int i; union { double d; float f; int w[2]; } u; volatile double d; volatile float f;
	for (i = 0; i < 10; i++) {
		u.d = d = (double)v[i]; show("lo", u.w[0]); show("hi", u.w[1]); u.d = (double)(ull)v[i]; show("ulo", u.w[0]); show("uhi", u.w[1]);
		u.f = f = (float)v[i]; show("f", u.w[0]); u.f = (float)(ull)v[i]; show("uf", u.w[0]);
		if (i != 5) { ll b = (ll)d; show("back", (int)b); show("back", (int)(b >> 32)); b = (ll)f; show("backf", (int)(b >> 32) ^ (int)b); }
	}
	d = 1.5e19; { ull b = (ull)d; show("u", (int)b); show("u", (int)(b >> 32)); }
	return 0;
}
