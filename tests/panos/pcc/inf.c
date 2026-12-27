/* Compiled on Panos with "pcc inf -float ieee" */
#include <math.h>
#include <stdio.h>

int main(void)
{
	volatile double x = 1e308;

	x *= 10;
	printf("%g %g %g %d%d %g\n", x, -x, x - x, x > 1e308, x - x != x - x, exp(1000));
	return 0;
}
