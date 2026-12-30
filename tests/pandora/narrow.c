/* Sums, differences and bits of char and short variables, in place */
#include "testio.h"

unsigned char uc; signed char sc; unsigned short us; short ss;
struct { short s; unsigned char c; } v[3];

static void four(const char *what)
{
	show(what, uc); show(what, sc); show(what, us); show(what, ss);
}

int main(void)
{
	int i;

	for (i = 0; i < 6; i++) {
		uc = i * 50; sc = i * 25; us = i * 13000; ss = i * 6500;
		uc += 254; sc += 126; us += 65534; ss += 32766; four("a ");
		uc -= 2; sc -= 2; us -= 2; ss -= 2; four("b ");
		uc = uc - 254; sc = sc - 120; us = us - 65530; ss = ss - 30000; four("c ");
		uc += 200; sc += 100; us += 40000; ss += 20000; four("d ");
		uc &= 0xf0; sc &= ~4; us &= 0xff0f; ss &= -256; four("e ");
		uc |= 0x81; sc |= -128; us |= 0x8001; ss ^= -1; four("f ");
		uc += sc; sc -= uc; us ^= ss; ss += us; four("g ");
		uc++; sc--; us--; ss++; four("h ");
		v[i % 3].s -= 7; v[i % 3].s += us; v[i % 3].c += 255; v[i % 3].c ^= uc;
		show("s", v[i % 3].s); show("c", v[i % 3].c);
	}
	return 0;
}
