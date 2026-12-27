/* Decimal to floating point, rounded correctly, with whole numbers of any length */
#include <ctype.h>
#include <errno.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

extern int _ieee;	/* infinities are welcome: see cieeemn.c */

#define WORDS 80		/* 2560 bits: room for the smallest double and 60 digits, with some to spare */
#define DIGITS 60		/* more only matter if they are not all zero */

typedef struct { unsigned int w[WORDS]; int n; } big;

static void times(big *b, unsigned int by, unsigned int carry)
{
	unsigned int low, high;
	int i;

	for (i = 0; i < b->n; i++) {
		low = (b->w[i] & 0xffff) * by + carry;
		high = (b->w[i] >> 16) * by + (low >> 16);
		b->w[i] = (high << 16) | (low & 0xffff);
		carry = high >> 16;
	}
	if (carry)
		b->w[b->n++] = carry;
}

static int bits(const big *b)
{
	unsigned int top;
	int n;

	if (b->n == 0)
		return 0;
	for (n = 0, top = b->w[b->n - 1]; top; top >>= 1)
		n++;
	return (b->n - 1) * 32 + n;
}

static void shift(big *b, int by)
{
	int words = by >> 5, i;

	by &= 31;
	if (b->n == 0)
		return;
	b->w[b->n] = 0;
	for (i = b->n; i >= 0; i--)
		b->w[i + words] = (b->w[i] << by) | (by && i ? b->w[i - 1] >> (32 - by) : 0);
	for (i = 0; i < words; i++)
		b->w[i] = 0;
	b->n += words + 1;
	while (b->n && b->w[b->n - 1] == 0)
		b->n--;
}

static int compare(const big *a, const big *b)
{
	int i;

	if (a->n != b->n)
		return a->n < b->n ? -1 : 1;
	for (i = a->n - 1; i >= 0; i--)
		if (a->w[i] != b->w[i])
			return a->w[i] < b->w[i] ? -1 : 1;
	return 0;
}

static void subtract(big *a, const big *b)
{
	unsigned int borrow = 0, x, y;
	int i;

	for (i = 0; i < a->n; i++) {
		x = a->w[i];
		y = i < b->n ? b->w[i] : 0;
		a->w[i] = x - y - borrow;
		borrow = x < y || (x == y && borrow);
	}
	while (a->n && a->w[a->n - 1] == 0)
		a->n--;
}

/* top / bottom, as a double. The NS32081 traps infinities and denormal numbers, so there are none in the results. */
static double ratio(big *top, big *bottom)
{
	union { double d; unsigned int w[2]; } r;
	unsigned int high = 0, low = 0, odd;
	int exponent = bits(top) - bits(bottom), places = 53, i;

	/* scale so that 1 <= top/bottom < 2 */
	if (exponent > 0)
		shift(bottom, exponent);
	else
		shift(top, -exponent);
	if (compare(top, bottom) < 0) {
		shift(top, 1);
		exponent--;
	}
	if (exponent > 1023) {
		errno = ERANGE;
		return _ieee ? INFINITY : HUGE_VAL;
	}
	if (exponent < -1022)
		places -= -1022 - exponent;
	if (places < 0) {
		errno = ERANGE;
		return 0.0;
	}
	for (i = 0; i < places; i++) {
		high = (high << 1) | (low >> 31);
		low <<= 1;
		if (compare(top, bottom) >= 0) {
			subtract(top, bottom);
			low |= 1;
		}
		shift(top, 1);
	}
	/* the rest, against a half; half way goes to even */
	odd = low & 1;
	i = compare(top, bottom);
	if (i > 0 || (i == 0 && odd))
		if (++low == 0)
			high++;
	/* adding, not combining, lets a carry out of the fraction raise the exponent */
	if (exponent >= -1022)
		high += (unsigned int)(exponent + 1022) << 20;
	if (high >= 0x7ff00000 || high < 0x100000) {
		errno = ERANGE;
		return high < 0x100000 ? 0.0 : _ieee ? INFINITY : HUGE_VAL;
	}
	r.w[1] = high;
	r.w[0] = low;
	return r.d;
}

/* The number, with a sign. The FPU traps the negation of an infinity. */
static double sign_of(double value, int negative)
{
	union { double d; unsigned int w[2]; } u;

	u.d = value;
	if (negative)
		u.w[1] ^= 0x80000000;
	return u.d;
}

/* Does s start with the word, in small letters or capitals? */
static int starts(const char *s, const char *word)
{
	while (*word)
		if ((*s++ | 32) != *word++)
			return 0;
	return 1;
}

double strtod(const char *s, char **end)
{
	const char *start = s, *mark;
	big *top, *bottom;
	double value = 0;
	int negative = 0, any = 0, point = 0, digits = 0, scale = 0, exponent = 0, sign, more = 0;

	while (isspace((unsigned char)*s))
		s++;
	if (*s == '-' || *s == '+')
		negative = *s++ == '-';
	if (starts(s, "inf") || starts(s, "nan")) {
		value = (*s | 32) == 'i' ? 1e999 : __builtin_nan("");	/* not floats: widening those traps */
		s += starts(s, "infinity") ? 8 : 3;
		if (end)
			*end = (char *)s;
		return sign_of(value, negative);
	}
	top = malloc(sizeof(big));
	bottom = malloc(sizeof(big));
	if (top == NULL || bottom == NULL)
		abort();
	top->n = 0;
	for (;; s++) {
		if (*s == '.' && !point) {
			point = 1;
			continue;
		}
		if (!isdigit((unsigned char)*s))
			break;
		any = 1;
		if (digits < DIGITS) {
			if (digits || *s != '0')
				digits++;
			times(top, 10, *s - '0');
			if (point)
				scale--;
		} else {
			more |= *s != '0';
			if (!point)
				scale++;
		}
	}
	if (any && (*s | 32) == 'e') {
		mark = s++;
		sign = 1;
		if (*s == '-' || *s == '+')
			sign = *s++ == '-' ? -1 : 1;
		if (isdigit((unsigned char)*s)) {
			for (; isdigit((unsigned char)*s); s++)
				if (exponent < 10000)
					exponent = exponent * 10 + *s - '0';
			scale += sign * exponent;
		} else
			s = mark;
	}
	if (end)
		*end = (char *)(any ? s : start);
	if (top->n) {
		if (more) {	/* enough to break a tie */
			times(top, 10, 1);
			scale--;
			digits++;
		}
		bottom->n = 1;
		bottom->w[0] = 1;
		if (scale + digits > 310)
			scale = 310;
		if (scale + digits >= -325) {
			for (; scale > 0; scale--)
				times(top, 10, 0);
			for (; scale < 0; scale++)
				times(bottom, 10, 0);
			value = ratio(top, bottom);
		} else
			errno = ERANGE;
	}
	free(top);
	free(bottom);
	return sign_of(value, negative);
}
