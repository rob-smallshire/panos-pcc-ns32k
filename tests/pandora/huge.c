/* Constants that the processor's floating point unit can't take: the compiler must not let it see them */
#include "testio.h"

static union { double d; int i[2]; } d[] = { { 1e999 }, { -1e999 }, { 1e300 * 1e300 }, { 1e-310 }, { 5e-324 }, { 1e-999 },
	{ 1.7976931348623157e308 }, { 2.2250738585072014e-308 } };
static union { float f; int i; } f[] = { { 1e39f }, { 1e-40f }, { 3.40282347e38f } };

int main(void)
{
	int i;

	for (i = 0; i < 8; i++) {
		show("high", d[i].i[1]);
		show("low", d[i].i[0]);
	}
	for (i = 0; i < 3; i++)
		show("float", f[i].i);
	return 0;
}
