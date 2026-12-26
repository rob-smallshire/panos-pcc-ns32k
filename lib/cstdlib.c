/* What Acorn's C library lacks of <stdlib.h> */
#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>

unsigned long long strtoull(const char *s, char **end, int base)
{
	const char *start = s;
	unsigned long long v = 0, most;
	int negative = 0, any = 0, over = 0, digit;

	while (isspace((unsigned char)*s))
		s++;
	if (*s == '-' || *s == '+')
		negative = *s++ == '-';
	if ((base == 0 || base == 16) && s[0] == '0' && (s[1] | 32) == 'x' && isxdigit((unsigned char)s[2]))
		s += 2, base = 16;
	else if (base == 0)
		base = *s == '0' ? 8 : 10;
	most = ULLONG_MAX / base;
	for (;; s++, any = 1) {
		if (isdigit((unsigned char)*s))
			digit = *s - '0';
		else if (isalpha((unsigned char)*s))
			digit = (*s | 32) - 'a' + 10;
		else
			break;
		if (digit >= base)
			break;
		if (v > most || v * base > ULLONG_MAX - digit)
			over = 1;
		v = v * base + digit;
	}
	if (end)
		*end = (char *)(any ? s : start);
	if (over) {
		errno = ERANGE;
		return ULLONG_MAX;
	}
	return negative ? -v : v;
}

long long strtoll(const char *s, char **end, int base)
{
	const char *p = s;
	unsigned long long v;
	int negative;

	while (isspace((unsigned char)*p))
		p++;
	negative = *p == '-';
	v = strtoull(negative ? p + 1 : s, end, base);
	if (negative && end && *end == p + 1)
		*end = (char *)s;
	if (v > (unsigned long long)LLONG_MAX + negative) {
		errno = ERANGE;
		return negative ? LLONG_MIN : LLONG_MAX;
	}
	return negative ? -v : v;
}

/* These two stay within 32 bits, for speed. A number that is too large gives the limit, as in ANSI C. */
unsigned long strtoul(const char *s, char **end, int base)
{
	const char *start = s;
	unsigned long v = 0, most;
	int negative = 0, any = 0, over = 0, digit;

	while (isspace((unsigned char)*s))
		s++;
	if (*s == '-' || *s == '+')
		negative = *s++ == '-';
	if ((base == 0 || base == 16) && s[0] == '0' && (s[1] | 32) == 'x' && isxdigit((unsigned char)s[2]))
		s += 2, base = 16;
	else if (base == 0)
		base = *s == '0' ? 8 : 10;
	most = ULONG_MAX / base;
	for (;; s++, any = 1) {
		if (isdigit((unsigned char)*s))
			digit = *s - '0';
		else if (isalpha((unsigned char)*s))
			digit = (*s | 32) - 'a' + 10;
		else
			break;
		if (digit >= base)
			break;
		if (v > most || v * base > ULONG_MAX - digit)
			over = 1;
		v = v * base + digit;
	}
	if (end)
		*end = (char *)(any ? s : start);
	if (over) {
		errno = ERANGE;
		return ULONG_MAX;
	}
	return negative ? -v : v;
}

long strtol(const char *s, char **end, int base)
{
	const char *p = s;
	unsigned long v;
	int negative;

	while (isspace((unsigned char)*p))
		p++;
	negative = *p == '-';
	v = strtoul(negative ? p + 1 : s, end, base);
	if (negative && end && *end == p + 1)
		*end = (char *)s;
	if (v > (unsigned long)LONG_MAX + negative) {
		errno = ERANGE;
		return negative ? LONG_MIN : LONG_MAX;
	}
	return negative ? -v : v;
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

/* Heapsort: no recursion and no bad cases */
void qsort(void *base, size_t n, size_t size, int (*compare)(const void *, const void *))
{
	char *a = base, *p, *q, t;
	size_t root, child, start = n / 2, end = n, i;

	if (n < 2)
		return;
	for (;;) {
		if (start > 0)
			start--;
		else {
			if (--end == 0)
				return;
			for (i = 0, p = a, q = a + end * size; i < size; i++)
				t = p[i], p[i] = q[i], q[i] = t;
		}
		for (root = start; (child = 2 * root + 1) < end; root = child) {
			if (child + 1 < end && (*compare)(a + child * size, a + (child + 1) * size) < 0)
				child++;
			p = a + root * size;
			q = a + child * size;
			if ((*compare)(p, q) >= 0)
				break;
			for (i = 0; i < size; i++)
				t = p[i], p[i] = q[i], q[i] = t;
		}
	}
}
