/* alloca, variable-length arrays and variable arguments */
#include "testio.h"
#include <stdarg.h>

static int fill(int n) { char *p = __builtin_alloca(n); int *q = __builtin_alloca(n * 4), i, s = 0; for (i = 0; i < n; i++) p[i] = i, q[i] = i * 3; for (i = 0; i < n; i++) s += p[i] + q[i]; return s; }
static int vla(int n, int m) { int a[n], b[m][n], i, j, s = 0; for (i = 0; i < n; i++) a[i] = i; for (j = 0; j < m; j++) for (i = 0; i < n; i++) b[j][i] = a[i] * j; for (j = 0; j < m; j++) s = s * 3 + b[j][n - 1]; return s + sizeof(a) + sizeof(b[0]); }
static int loop(int n) { int i, s = 0; for (i = 1; i < n; i++) { short t[i]; t[i - 1] = i; s += t[i - 1]; s += fill(i); } return s; }
static int va(const char *f, ...) { va_list ap, two; int s = 0; long long v; double d; va_start(ap, f); va_copy(two, ap); for (; *f; f++) switch (*f) { case 'i': s = s * 7 + va_arg(ap, int); break; case 'l': v = va_arg(ap, long long); s = s * 7 + (int)(v >> 32) + (int)v; break; case 's': s += *va_arg(ap, char *); break; } s += va_arg(two, int); va_end(ap); va_end(two); return s; }
static int last(char c, short last, ...) { va_list ap; int r; va_start(ap, last); r = va_arg(ap, int) + last * c; va_end(ap); return r; }

int main(void)
{
	show("alloca", fill(33)); show("vla", vla(7, 5)); show("loop", loop(20));
	show("va", va("iilsi", 5, -6, 0x300000004LL, "A", 9)); show("last", last(3, -4, 1000));
	return 0;
}
