/* The headers must leave their functions' names to members, labels and variables; and too long a name for a file is refused */
struct parts { unsigned exp : 11; int log, printf, remove, exit; };
#include <errno.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#include <signal.h>
#include <stdint.h>
#include <sys/types.h>

/* Each limit must be that of its type */
#define SIGNED(type, name) _Static_assert(name##_MAX == (type)(~0ULL >> (65 - 8 * sizeof(type))) && name##_MIN == -name##_MAX - 1, #name)
#define UNSIGNED(type, name) _Static_assert(name##_MAX == (type)-1, #name)
SIGNED(int8_t, INT8); UNSIGNED(uint8_t, UINT8);
SIGNED(int_least8_t, INT_LEAST8); UNSIGNED(uint_least8_t, UINT_LEAST8);
SIGNED(int_fast8_t, INT_FAST8); UNSIGNED(uint_fast8_t, UINT_FAST8);
SIGNED(int16_t, INT16); UNSIGNED(uint16_t, UINT16);
SIGNED(int_least16_t, INT_LEAST16); UNSIGNED(uint_least16_t, UINT_LEAST16);
SIGNED(int_fast16_t, INT_FAST16); UNSIGNED(uint_fast16_t, UINT_FAST16);
SIGNED(int32_t, INT32); UNSIGNED(uint32_t, UINT32);
SIGNED(int_least32_t, INT_LEAST32); UNSIGNED(uint_least32_t, UINT_LEAST32);
SIGNED(int_fast32_t, INT_FAST32); UNSIGNED(uint_fast32_t, UINT_FAST32);
SIGNED(int64_t, INT64); UNSIGNED(uint64_t, UINT64);
SIGNED(int_least64_t, INT_LEAST64); UNSIGNED(uint_least64_t, UINT_LEAST64);
SIGNED(int_fast64_t, INT_FAST64); UNSIGNED(uint_fast64_t, UINT_FAST64);
SIGNED(intptr_t, INTPTR); UNSIGNED(uintptr_t, UINTPTR); SIGNED(intmax_t, INTMAX); UNSIGNED(uintmax_t, UINTMAX);
SIGNED(ptrdiff_t, PTRDIFF); UNSIGNED(size_t, SIZE); SIGNED(sig_atomic_t, SIG_ATOMIC); SIGNED(wchar_t, WCHAR);
_Static_assert(SSIZE_MAX == SIZE_MAX / 2 && sizeof(ssize_t) == sizeof(size_t) && (ssize_t)-1 < 0, "SSIZE");
_Static_assert(sizeof(INTMAX_C(1)) == sizeof(intmax_t) && UINTMAX_C(0) - 1 == UINTMAX_MAX && INT8_C(-5) == -5, "constants");

static double twice(double (*function)(double), double x) { return function(x) + function(x); }
static int local(int log) { int floor = log * 2; goto exp; floor = 0; exp: return floor; }
static double inner(double x) { extern double sqrt(double); double cos(double); return sqrt(x) + cos(0); }

int main(void)
{
	static const int lengths[] = { 10, 30, 31, 60, 75, 80, 100, 200, 256 };
	struct parts p = { 1023, 1, 2, 3, 4 };
	int (*out)(const char *, ...) = printf;
	void (*release)(void *) = free;
	char name[300], *text = realloc(0, 20);
	int i;
	FILE *f;

	out("members %d %d %d %d %d\n", p.exp, p.log, p.printf, p.remove, p.exit);
	out("local %d\n", local(21));
	out("pointers %.3f %.3f\n", twice(exp, 1), twice(&floor, 2.5));
	out("inner %.3f\n", inner(16));
	strcpy(text, "allocated"); puts(text); release(text); release(0);
	for (i = 0; i < sizeof lengths / sizeof lengths[0]; i++) {
		memset(name, 'n', lengths[i]); name[lengths[i]] = 0;
		errno = 0; f = fopen(name, "rb"); printf("%d %s %d", lengths[i], f ? "opened" : "NULL", errno == ENAMETOOLONG);
		printf(" %d %d\n", remove(name), rename(name, name));
	}
	strcpy(name, "store:"); memset(name + 6, 'n', 200); name[206] = 0; printf("device %d\n", fopen(name, "w") == NULL);
	return 0;
}
