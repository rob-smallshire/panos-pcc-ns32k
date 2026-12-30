/* Numbers of all sizes printed in all ways. The expected text is what a modern C library prints. */
#include <stdio.h>
int main(void) { static double v[] = { 0, 1, -1.5, 0.1, 3.14159e10, 1e9, 999999.5, 1234567890123.0, 1e-3, 2.5, 0.000244140625, 1e18, 2e18, 3e18, 1e-5, 1e300, 5e-324, 4294967296.0, 4294967295.5, 123456789012345678.0 }; int i; unsigned long long n = 1; long long k = -1;
 for (i = 0; i < 20; i++) printf("%f %e %g %.0f %.10g %.3e %12.4f|\n", v[i], v[i], v[i], v[i], v[i], v[i], v[i]);
 for (i = 0; i < 64; i++, n = n * 2 + (i % 3 == 0), k = k * 2 - (i & 1)) printf("%llu %lld %llx %llo %u %d %x\n", n, k, n, n, (unsigned)n, (int)k, (unsigned)n); return 0; }
