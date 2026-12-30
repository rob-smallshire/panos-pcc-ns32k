/* Sums that the compiler works out: negative ones must round like the others */
#include "testio.h"

typedef union { double d; int w[2]; } words;
static double sums[] = {
	-7.793456650614506 + -8.581011709533717, 7.793456650614506 + 8.581011709533717,
	-9.71162985230288e-05 + 1.965694395129306e-06, 9.71162985230288e-05 - 1.965694395129306e-06,
	-29247.66194065025 - 0.10386465180470933, 29247.66194065025 + 0.10386465180470933,
	0.0007291313685303408 + -1.5014295859466933, 1.5014295859466933 - 0.0007291313685303408,
	-1.1 - 2.2, -0.1 * 3.3, -1.0 / 3, 0.3 - 0.1 - 0.7,
};

int main(void)
{
	words u;
	int i;

	for (i = 0; i < sizeof sums / sizeof sums[0]; i++) {
		u.d = sums[i];
		show("low", u.w[0]);
		show("high", u.w[1]);
	}
	return 0;
}
