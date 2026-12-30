/* The string functions, ctype, sorting, numbers and the heap, compared with the plainest C */
#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static char a[80], b[80], c[80];
static int wrong;
static unsigned long seed = 1;

static unsigned int next(void)
{
	seed = seed * 1103515245 + 12345;
	return seed >> 16 & 0x7fff;
}

static void check(int ok, const char *what, int i, int j, int k)
{
	if (!ok && ++wrong < 20)
		printf("wrong: %s %d %d %d\n", what, i, j, k);
}

static int sign(int n) { return n < 0 ? -1 : n > 0; }

/* what is in b must be FROM without its first N bytes changed as told, and # elsewhere */
static void clear(void)
{
	memset(b, '#', 80);
	memset(c, '#', 80);
}

static int plaincmp(const char *s, const char *t, int n)
{
	for (; n; n--, s++, t++) {
		if (*s != *t)
			return *s - *t;
		if (*s == 0)
			break;
	}
	return 0;
}

static void copies(void)
{
	int from, to, n, i, len;

	for (from = 0; from < 4; from++)
		for (to = 0; to < 4; to++)
			for (len = 0; len < 12; len++) {
				for (i = 0; i < len; i++)
					a[from + i] = 'a' + i;
				a[from + len] = 0;
				a[from + len + 1] = 'x';
				check(strlen(a + from) == len, "strlen", from, len, 0);
				clear();
				for (i = 0; i <= len; i++)
					c[to + i] = a[from + i];
				check(strcpy(b + to, a + from) == b + to && !memcmp(b, c, 80), "strcpy", from, to, len);
				clear();
				strcpy(b + to, "uvw");
				strcpy(c + to, "uvw");
				for (i = 0; i <= len; i++)
					c[to + 3 + i] = a[from + i];
				check(strcat(b + to, a + from) == b + to && !memcmp(b, c, 80), "strcat", from, to, len);
				for (n = 0; n < 14; n++) {
					clear();
					for (i = 0; i < n; i++)
						c[to + i] = i < len ? a[from + i] : 0;
					check(strncpy(b + to, a + from, n) == b + to && !memcmp(b, c, 80), "strncpy", to, len, n);
					clear();
					strcpy(b + to, "uv");
					strcpy(c + to, "uv");
					for (i = 0; i < n && i < len; i++)
						c[to + 2 + i] = a[from + i];
					c[to + 2 + i] = 0;
					check(strncat(b + to, a + from, n) == b + to && !memcmp(b, c, 80), "strncat", to, len, n);
				}
			}
}

static void searches(void)
{
	int i, j, n, k;
	char *p, *q;

	for (i = 0; i < 1500; i++) {
		n = next() % 20;
		for (j = 0; j < n; j++)
			a[j] = "ab\377c"[next() % 4];
		a[n] = 0;
		a[n + 1] = 'a';
		k = next() % 5;
		for (j = 0; j < k; j++)
			b[j] = "ab\377c"[next() % 4];
		b[k] = 0;
		for (p = a; *p != 'a' && *p; p++)
			;
		check(strchr(a, 'a') == (*p ? p : NULL), "strchr", i, n, 0);
		check(strchr(a, 0) == a + n && strrchr(a, 0) == a + n, "strchr 0", i, n, 0);
		for (p = a + n; p >= a && *p != 'a'; p--)
			;
		check(strrchr(a, 'a') == (p >= a ? p : NULL), "strrchr", i, n, 0);
		for (p = a; plaincmp(p, b, k) && *p; p++)
			;
		q = strstr(a, b);
		check(q == (plaincmp(p, b, k) ? NULL : p), "strstr", i, n, k);
		for (j = 0; j < 6; j++)
			check(sign(strncmp(a, b, j)) == sign(plaincmp(a, b, j)), "strncmp", i, n, j);
		check(sign(strcmp(a, b)) == sign(plaincmp(a, b, 100)), "strcmp", i, n, k);
	}
}

static void kinds(void)
{
	int i, up, low, digit;

	for (i = -1; i < 256; i++) {
		up = i >= 'A' && i <= 'Z';
		low = i >= 'a' && i <= 'z';
		digit = i >= '0' && i <= '9';
		check(!isupper(i) == !up && !islower(i) == !low && !isdigit(i) == !digit, "case", i, 0, 0);
		check(!isalpha(i) == !(up || low) && !isalnum(i) == !(up || low || digit), "alpha", i, 0, 0);
		check(!isspace(i) == !(i == ' ' || (i >= 9 && i <= 13)), "space", i, 0, 0);
		check(!iscntrl(i) == !((i >= 0 && i < 32) || i == 127), "cntrl", i, 0, 0);
		check(!isprint(i) == !(i >= 32 && i < 127) && !isgraph(i) == !(i > 32 && i < 127), "print", i, 0, 0);
		check(!ispunct(i) == !(i > 32 && i < 127 && !up && !low && !digit), "punct", i, 0, 0);
		check(!isxdigit(i) == !(digit || (i >= 'a' && i <= 'f') || (i >= 'A' && i <= 'F')), "xdigit", i, 0, 0);
		check(toupper(i) == (low ? i - 32 : i) && tolower(i) == (up ? i + 32 : i), "toupper", i, 0, 0);
		check(!(isalpha)(i) == !isalpha(i), "function", i, 0, 0);
	}
}

struct item { short key; char rest[5]; };
static int compares;
static int by_int(const void *x, const void *y) { compares++; return *(const int *)x < *(const int *)y ? -1 : *(const int *)x > *(const int *)y; }
static int by_key(const void *x, const void *y) { return ((const struct item *)x)->key - ((const struct item *)y)->key; }

static void sorts(void)
{
	static int v[600];
	static struct item items[50];
	int n, kind, i, sum, most = 0;

	for (n = 0; n <= 600; n = n < 12 ? n + 1 : n * 3)
		for (kind = 0; kind < 6; kind++) {
			for (sum = i = 0; i < n; i++) {
				v[i] = kind == 0 ? (int)next() - 16000 : kind == 1 ? i : kind == 2 ? -i : kind == 3 ? 7 : kind == 4 ? next() % 4 : i ^ 1;
				sum += v[i] * v[i];
			}
			compares = 0;
			qsort(v, n, sizeof(int), by_int);
			if (n == 324 && compares > most)
				most = compares;
			for (i = 0; i < n; i++) {
				sum -= v[i] * v[i];
				check(i == 0 || v[i - 1] <= v[i], "qsort", n, kind, i);
			}
			check(sum == 0, "qsort lost", n, kind, 0);
		}
	printf("324 sorted: %s\n", most > 1000 && most < 6000 ? "ok" : "too many compared");
	for (i = 0; i < 50; i++) {
		items[i].key = next();
		sprintf(items[i].rest, "%d", items[i].key % 1000);
	}
	qsort(items, 50, sizeof(struct item), by_key);
	for (i = 0; i < 50; i++)
		check((i == 0 || items[i - 1].key <= items[i].key) && atoi(items[i].rest) == items[i].key % 1000, "qsort 8", i, 0, 0);
}

static void number(const char *s, int base)
{
	char *end;
	long v;
	unsigned long u;
	long long w;

	errno = 0;
	v = strtol(s, &end, base);
	printf("\"%s\" %d: %ld", s, base, v);
	printf(" +%d%s", (int)(end - s), errno == ERANGE ? " range" : "");
	errno = 0;
	u = strtoul(s, &end, base);
	printf(", %lu +%d%s", u, (int)(end - s), errno == ERANGE ? " range" : "");
	errno = 0;
	w = strtoll(s, &end, base);
	printf(", %lld +%d%s\n", w, (int)(end - s), errno == ERANGE ? " range" : "");
}

/* Every block has its own number in it, all the time */
static void heap(void)
{
	static unsigned char *p[150];
	static int size[150];
	unsigned char *q;
	int i, j, k, n;

	for (i = 0; i < 3000; i++) {
		j = next() % 150;
		n = next() % 16 ? next() % 80 : next() % 3000;
		for (k = 0; p[j] && k < size[j]; k += k < 8 ? 1 : 17)
			check(p[j][k] == j, "heap", i, j, k);
		if (p[j] && next() % 3) {
			free(p[j]);
			p[j] = NULL;
			continue;
		}
		if (p[j] == NULL && next() % 8 == 0) {
			q = calloc(n, 1);
			for (k = 0; k < n; k++)
				check(q[k] == 0, "calloc", i, j, k);
		} else {
			k = size[j];
			q = realloc(p[j], n);
			if (p[j])
				for (k = k < n ? k : n; --k >= 0; )
					check(q[k] == j, "realloc", i, j, k);
		}
		check(q != NULL && ((int)q & 3) == 0, "block", i, j, n);
		p[j] = q;
		size[j] = n;
		memset(q, j, n);
	}
	for (j = 0; j < 150; j++)
		free(p[j]);
}

int main(void)
{
	copies();
	searches();
	kinds();
	sorts();
	heap();
	number("  -123abc", 10);
	number("0x1fG", 0);
	number("0x", 16);
	number("077", 0);
	number("zz", 36);
	number("- 5", 10);
	number("-+5", 10);
	number("", 10);
	number("2147483647", 10);
	number("2147483648", 10);
	number("-2147483648", 10);
	number("-2147483649", 10);
	number("4294967295", 10);
	number("4294967296", 10);
	number("99999999999999999999", 10);
	number("-9223372036854775808", 10);
	printf("%d %d %d %ld\n", atoi(" \t-42x"), atoi("+7"), atoi("x"), atol("123456789"));
	printf("%d wrong\n", wrong);
	return 0;
}
