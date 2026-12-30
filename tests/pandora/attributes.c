/* Static functions which must be called in the usual way, though nothing takes their address */
#include "testio.h"

static int __attribute__((stdcall)) removes(int a, int b)
{
	return a * 3 + b;
}

static int __attribute__((no_callee_saved_registers)) destroys(int a)
{
#ifdef __ns32k__
	__asm__ volatile("	movqd 1,r4\n	movqd 2,r5\n	movqd 3,r6\n	movqd 4,r7");
#endif
	return a * 7;
}

static int plain(int a, int b)
{
	return a * 9 + b;
}

int main(void)
{
	int i, sum = 0, last = 100, step = 3;

	for (i = 0; i < 5; i++) {
		sum += destroys(i) + step;
		sum += removes(i, last) * 2;
		last -= plain(i, step);
		show("sum", sum);
		show("last", last);
	}
	return 0;
}
