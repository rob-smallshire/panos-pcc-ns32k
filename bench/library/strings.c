/* Functions of the library for strings, numbers, characters and sorting */
#include "bench.h"
#include <ctype.h>
#define TIMES(name, times, what) { long i; START for (i = 0; i < times; i++) { what; } REPORT(name, times, 0) }

static char a[300], b[300], text[1000];
static int numbers[500], kept;

static int compare(const int *p, const int *q)
{
	return *p - *q;
}

int main(void)
{
	static const int lengths[] = { 0, 8, 64 };
	char name[30];
	int n, k;
	unsigned seed = 1;

	TIMES("empty-loop", 1000, kept = i)
	for (k = 0; k < 3; k++) {
		n = lengths[k];
		for (seed = 0; seed < n; seed++)
			a[seed] = 'a' + (seed & 15);
		a[n] = 0;
		strcpy(b, a);
#define SIZED(function, what) sprintf(name, "%s-%d", function, n); TIMES(name, 1000, what)
		SIZED("strlen", kept = strlen(a))
		SIZED("strcpy", strcpy(text, a))
		SIZED("strcmp", kept = strcmp(a, b))
		SIZED("strncmp", kept = strncmp(a, b, 100))
		SIZED("strncpy", strncpy(text, a, 64))
		SIZED("strcat", text[0] = 0; strcat(text, a))
	}
	TIMES("isalpha-toupper", 5000, if (isalpha(a[i & 63])) kept = toupper(a[i & 63]))
	TIMES("atoi", 1000, kept = atoi("-12345"))
	TIMES("atof", 200, kept = atof("3.14159265"))
	TIMES("sprintf-d", 200, sprintf(text, "%d", 12345))
	TIMES("sprintf-s", 200, sprintf(text, "name %s, %c", "of a file", 'x'))
	TIMES("sprintf-x", 200, sprintf(text, "%08x %5d", 0x1234abcd, 42))
	TIMES("sprintf-f", 100, sprintf(text, "%.3f", 3.14159))
	TIMES("sprintf-e", 100, sprintf(text, "%e", 3.14159e10))
	TIMES("sscanf-d", 200, sscanf("12345 678", "%d %d", &n, &k))
#ifndef ACORN	/* Acorn's library doesn't have these */
	for (n = 0; n < 500; n++) {
		seed = seed * 1103515245 + 12345;
		numbers[n] = seed >> 16 & 0x7fff;
	}
	TIMES("qsort-500", 1, qsort(numbers, 500, sizeof(int), compare))
	for (n = 1; n < 500; n++)
		if (numbers[n - 1] > numbers[n])
			printf("not sorted\n");
	TIMES("qsort-sorted", 1, qsort(numbers, 500, sizeof(int), compare))
	TIMES("memcpy-8", 1000, memcpy(text, a, 8))
	TIMES("memcpy-256", 1000, memcpy(text, a, 256))
	TIMES("memcpy-odd-256", 1000, memcpy(text + 1, a, 256))
	TIMES("memset-8", 1000, memset(text, 0, 8))
	TIMES("memset-256", 1000, memset(text, 0, 256))
	TIMES("memcmp-64", 1000, kept = memcmp(a, b, 64))
	TIMES("memchr-64", 1000, kept = memchr(a, 'z', 64) != 0)
	TIMES("strchr-64", 1000, kept = strchr(a, 'z') != 0)
	TIMES("strrchr-64", 1000, kept = strrchr(a, 'z') != 0)
	TIMES("strstr-64", 200, kept = strstr(a, "nopz") != 0)
	TIMES("bsearch-500", 200, kept = bsearch(&numbers[77], numbers, 500, sizeof(int), (int (*)(const void *, const void *))compare) != 0)
	TIMES("strtol", 500, kept = strtol("0x1234", NULL, 0))
	TIMES("rand", 1000, kept = rand())
#endif
	return 0;
}
