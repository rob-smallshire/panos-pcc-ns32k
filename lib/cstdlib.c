/* What Acorn's C library lacks of <stdlib.h> */
#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>

/* The number at s after spaces and a sign: *ps is where it ends, or NULL if there is none. An overflow gives the largest. */
static unsigned long long parsell(const char **ps, int base, int *negative, int *over)
{
	const char *s = *ps;
	unsigned long long v = 0, most = 0;
	unsigned int digit, low = 0;		/* most numbers need only 32 bits: v isn't used until they don't */
	int any = 0;

	while (isspace((unsigned char)*s))
		s++;
	*negative = *s == '-';
	if (*s == '-' || *s == '+')
		s++;
	if ((base == 0 || base == 16) && s[0] == '0' && (s[1] | 32) == 'x' && isxdigit((unsigned char)s[2]))
		s += 2, base = 16;
	else if (base == 0)
		base = *s == '0' ? 8 : 10;
	*over = 0;
	for (;; s++, any = 1) {
		digit = (unsigned char)*s - '0';
		if (digit > 9) {
			digit = ((unsigned char)*s | 32) - 'a';
			if (digit > 25)
				break;
			digit += 10;
		}
		if (digit >= base)
			break;
		if (most == 0) {
			if (low <= (UINT_MAX - 35) / 36) {
				low = low * base + digit;
				continue;
			}
			v = low;
			most = ULLONG_MAX / base;
		}
		if (v >= most && (v > most || v * base > ULLONG_MAX - digit))
			*over = 1;
		v = v * base + digit;
	}
	*ps = any ? s : NULL;
	return most == 0 ? low : *over ? ULLONG_MAX : v;
}

unsigned long long strtoull(const char *s, char **end, int base)
{
	const char *p = s;
	int negative, over;
	unsigned long long v = parsell(&p, base, &negative, &over);

	if (end)
		*end = (char *)(p ? p : s);
	if (over) {
		errno = ERANGE;
		return v;
	}
	return negative ? -v : v;
}

long long strtoll(const char *s, char **end, int base)
{
	const char *p = s;
	int negative, over;
	unsigned long long v = parsell(&p, base, &negative, &over);

	if (end)
		*end = (char *)(p ? p : s);
	if (v > (unsigned long long)LLONG_MAX + negative) {
		errno = ERANGE;
		return negative ? LLONG_MIN : LLONG_MAX;
	}
	return negative ? -v : v;
}

/* These two stay within 32 bits, for speed */
/* The number at s after spaces and a sign: *ps is where it ends, or NULL if there is none. An overflow gives the largest. */
static unsigned long parse(const char **ps, int base, int *negative, int *over)
{
	const char *s = *ps;
	unsigned long v = 0, most;
	unsigned int digit;
	int any = 0;

	while (isspace((unsigned char)*s))
		s++;
	*negative = *s == '-';
	if (*s == '-' || *s == '+')
		s++;
	if ((base == 0 || base == 16) && s[0] == '0' && (s[1] | 32) == 'x' && isxdigit((unsigned char)s[2]))
		s += 2, base = 16;
	else if (base == 0)
		base = *s == '0' ? 8 : 10;
	most = ULONG_MAX / base;
	*over = 0;
	for (;; s++, any = 1) {
		digit = (unsigned char)*s - '0';
		if (digit > 9) {
			digit = ((unsigned char)*s | 32) - 'a';
			if (digit > 25)
				break;
			digit += 10;
		}
		if (digit >= base)
			break;
		if (v >= most && (v > most || v * base > ULONG_MAX - digit))
			*over = 1;
		v = v * base + digit;
	}
	*ps = any ? s : NULL;
	return *over ? ULONG_MAX : v;
}

unsigned long strtoul(const char *s, char **end, int base)
{
	const char *p = s;
	int negative, over;
	unsigned long v = parse(&p, base, &negative, &over);

	if (end)
		*end = (char *)(p ? p : s);
	if (over) {
		errno = ERANGE;
		return v;
	}
	return negative ? -v : v;
}

long strtol(const char *s, char **end, int base)
{
	const char *p = s;
	int negative, over;
	unsigned long v = parse(&p, base, &negative, &over);

	if (end)
		*end = (char *)(p ? p : s);
	if (v > (unsigned long)LONG_MAX + negative) {
		errno = ERANGE;
		return negative ? LONG_MIN : LONG_MAX;
	}
	return negative ? -v : v;
}

int atoi(const char *s)
{
	int v = 0, negative;
	unsigned int digit;

	while (isspace((unsigned char)*s))
		s++;
	negative = *s == '-';
	if (*s == '-' || *s == '+')
		s++;
	for (; (digit = (unsigned char)*s - '0') <= 9; s++)
		v = v * 10 + digit;
	return negative ? -v : v;
}

long atol(const char *s)
{
	return atoi(s);
}

void *bsearch(const void *key, const void *base, size_t n, size_t size, int (*compare)(const void *, const void *))
{
	const char *low = base, *middle;
	int order;

	while (n > 0) {
		middle = low + n / 2 * size;
		order = (*compare)(key, middle);
		if (order == 0)
			return (void *)middle;
		if (order > 0) {
			low = middle + size;
			n--;
		}
		n /= 2;
	}
	return NULL;
}

static void swap(char *p, char *q, size_t size)
{
	size_t n;

	if ((((int)p | size) & 3) == 0)
		for (n = size / 4; n; n--) {
			long t = *(long *)p;

			*(long *)p = *(long *)q;
			*(long *)q = t;
			p += 4;
			q += 4;
		}
	else
		for (n = size; n; n--) {
			char t = *p;

			*p++ = *q;
			*q++ = t;
		}
}

typedef int comparison(const void *, const void *);

/* It has no bad cases, but takes twice as long as the next */
static void heapsort(char *a, size_t n, size_t size, comparison *compare)
{
	char *p, *q;
	size_t root, child, start = n / 2, end = n;

	for (;;) {
		if (start > 0)
			start--;
		else {
			if (--end == 0)
				return;
			swap(a, a + end * size, size);
		}
		for (root = start; (child = 2 * root + 1) < end; root = child) {
			q = a + child * size;
			if (child + 1 < end && (*compare)(q, q + size) < 0)
				child++, q += size;
			p = a + root * size;
			if ((*compare)(p, q) >= 0)
				break;
			swap(p, q, size);
		}
	}
}

/* Quicksort, on the median of three, until the parts are small. If they don't get small soon enough, heapsort does the rest. */
static void quicksort(char *a, size_t n, size_t size, comparison *compare, int depth)
{
	char *low, *high, *middle, *last;

	while (n > 7) {
		if (--depth < 0) {
			heapsort(a, n, size, compare);
			return;
		}
		last = a + (n - 1) * size;
		middle = a + n / 2 * size;
		/* put the median first, one that isn't greater before it can stop the search down, and one that isn't less last */
		if ((*compare)(middle, last) > 0)
			swap(middle, last, size);
		if ((*compare)(a, middle) < 0)
			swap(a, middle, size);
		if ((*compare)(a, last) > 0)
			swap(a, last, size);
		low = a;
		high = last;
		for (;;) {
			do
				low += size;
			while (low < last && (*compare)(low, a) < 0);
			do
				high -= size;
			while ((*compare)(high, a) > 0);
			if (low >= high)
				break;
			swap(low, high, size);
		}
		swap(a, high, size);
		/* the smaller part first, which limits the stack */
		if (high - a < last - high) {
			quicksort(a, (high - a) / size, size, compare, depth);
			a = high + size;
			n = (last - high) / size;
		} else {
			quicksort(high + size, (last - high) / size, size, compare, depth);
			n = (high - a) / size;
		}
	}
	for (last = a + n * size, high = a + size; high < last; high += size)
		for (low = high; low > a && (*compare)(low - size, low) > 0; low -= size)
			swap(low - size, low, size);
}

void qsort(void *base, size_t n, size_t size, int (*compare)(const void *, const void *))
{
	size_t k;
	int depth = 2;

	if (size == 0)
		return;
	for (k = n; k; k /= 2)
		depth += 2;
	if (n > 1)
		quicksort(base, n, size, compare, depth);
}
