/* Formatted output. Acorn's has no vprintf family and no %lld, and prints %lX wrongly.
 * Its ecvt is wrong after 15 digits, and overflows with the largest numbers. */
#include <stdio.h>
#include <string.h>

struct out {
	FILE *file;		/* or */
	char *next, *end;	/* a buffer */
	int count;
};

static void put(struct out *o, int c)
{
	o->count++;
	if (o->file)
		(void)putc(c, o->file);
	else if (o->next < o->end)
		*o->next++ = (char)c;
}

static void repeat(struct out *o, int c, int n)
{
	while (n-- > 0)
		put(o, c);
}

/* Write the digits of v backwards from end, and return their start */
static char *digits(char *end, unsigned long long v, int base, const char *figures)
{
	unsigned int low;

	while (v > 0xffffffffU) {
		*--end = figures[(int)(v % base)];
		v /= base;
	}
	for (low = (unsigned int)v; low; low /= base)
		*--end = figures[low % base];
	return end;
}

#ifndef NO_FLOAT
/*
 * All of a double's digits, exactly: four to a word, least first, with the whole part from word POINT up. The smallest
 * has 1074 digits after the point.
 */
#define POINT 270
#define TOP 350

struct decimal {
	unsigned short w[TOP];
	int low, high;		/* the words in use are from low to before high */
};

/* Multiply by 2^by and add a number, both of up to 16 bits */
static void larger(struct decimal *n, int by, unsigned int add)
{
	int i;

	for (i = POINT; i < n->high; i++) {
		add += (unsigned int)n->w[i] << by;
		n->w[i] = add % 10000;
		add /= 10000;
	}
	for (; add; add /= 10000)
		n->w[n->high++] = add % 10000;
}

/* Divide by 2^by */
static void smaller(struct decimal *n, int by)
{
	unsigned int rest = 0;
	int i;

	for (i = n->high - 1; i >= n->low || rest; i--) {
		if (i < n->low)
			n->w[n->low = i] = 0;
		rest = rest * 10000 + n->w[i];
		n->w[i] = rest >> by;
		rest &= (1 << by) - 1;
	}
	while (n->high > n->low && n->w[n->high - 1] == 0)
		n->high--;
}

/* The digit that counts 10^place */
static int digit(const struct decimal *n, int place)
{
	int i = (place + POINT * 4) >> 2, v;

	if (i < n->low || i >= n->high)
		return 0;
	v = n->w[i];
	for (place &= 3; place; place--)
		v /= 10;
	return v % 10;
}

/*
 * The digits of a number, rounded, to even if it is half way: so many in all, or, if fixed, so many after the point and
 * at least one before it. Returns the power of ten of the first.
 */
static int decimal(char *to, unsigned int high, unsigned int low, int count, int fixed)
{
	struct decimal n;
	int exponent = high >> 20 & 0x7ff, first, place, last, by, i;
	char *p = to;

	high &= 0xfffff;
	if (exponent)
		high |= 0x100000;
	else
		exponent = 1;
	exponent -= 1075;
	n.low = n.high = POINT;
	larger(&n, 0, high);
	larger(&n, 16, low >> 16);
	larger(&n, 16, low & 0xffff);
	for (; exponent > 0; exponent -= by)
		larger(&n, by = exponent > 16 ? 16 : exponent, 0);
	for (; exponent < 0; exponent += by)
		smaller(&n, by = exponent < -16 ? 16 : -exponent);

	first = 0;
	if (n.high > n.low)
		for (first = (n.high - POINT) * 4 - 1; digit(&n, first) == 0; first--)
			;
	if (fixed && first < 0)
		first = 0;
	last = fixed ? -count : first - count + 1;
	for (place = first; place >= last; place--)
		*p++ = digit(&n, place) + '0';
	*p = 0;
	by = digit(&n, place);
	if (by == 5 && !(p[-1] & 1)) {		/* half, or more? */
		for (i = n.low * 4 - POINT * 4; i < place && digit(&n, i) == 0; i++)
			;
		if (i >= place)
			by = 0;
	}
	if (by >= 5) {
		while (p > to && p[-1] == '9')
			*--p = '0';
		if (p > to)
			p[-1]++;
		else {		/* all were 9 */
			memmove(to + 1, to, strlen(to) + 1);
			*to = '1';
			first++;
			if (!fixed)
				to[count] = 0;
		}
	}
	return first;
}

/* Write a floating point number with %e, %f or %g, without its sign; return its length */
static int real(char *text, unsigned int high, unsigned int low, int precision, int conversion, int alternative)
{
	char *p = text, *d, figures[380];
	int i, style = conversion | 32, exponent;

	if ((high >> 20 & 0x7ff) == 0x7ff) {
		if (conversion & 32)
			memcpy(text, (high & 0xfffff) | low ? "nan" : "inf", 3);
		else
			memcpy(text, (high & 0xfffff) | low ? "NAN" : "INF", 3);
		return 3;
	}
	if (precision < 0)
		precision = 6;
	if (precision > 60)
		precision = 60;
	if (style == 'g') {
		if (precision == 0)
			precision = 1;
		exponent = decimal(figures, high, low, precision, 0);
		if (exponent < -4 || exponent >= precision)
			style = 'e', precision--;
		else
			style = 'f', precision -= exponent + 1;
	}
	exponent = decimal(figures, high, low, style == 'e' ? precision + 1 : precision, style != 'e');
	d = figures;
	for (i = style == 'e' ? 0 : exponent; i >= 0; i--)
		*p++ = *d++;
	if (precision > 0 || alternative)
		*p++ = '.';
	while (*d)
		*p++ = *d++;
	if ((conversion | 32) == 'g' && !alternative && memchr(text, '.', p - text)) {
		while (p[-1] == '0')
			p--;
		if (p[-1] == '.')
			p--;
	}
	if (style == 'e') {
		*p++ = conversion & 32 ? 'e' : 'E';
		*p++ = exponent < 0 ? '-' : '+';
		if (exponent < 0)
			exponent = -exponent;
		if (exponent >= 100)
			*p++ = exponent / 100 + '0';
		*p++ = exponent / 10 % 10 + '0';
		*p++ = exponent % 10 + '0';
	}
	return p - text;
}
#endif

static int format(struct out *o, const char *f, va_list ap)
{
	static const char lower[] = "0123456789abcdef", upper[] = "0123456789ABCDEF";
	char text[400], prefix[3], *s, *p;
	int c, left, zero, plus, space, alternative, width, precision, length, size, base, zeros;
	unsigned long long v;

	while ((c = *f++) != 0) {
		if (c != '%') {
			put(o, c);
			continue;
		}
		left = zero = plus = space = alternative = width = size = 0;
		precision = -1;
		for (;; f++) {
			if (*f == '-') left = 1;
			else if (*f == '0') zero = 1;
			else if (*f == '+') plus = 1;
			else if (*f == ' ') space = 1;
			else if (*f == '#') alternative = 1;
			else break;
		}
		if (*f == '*') {
			f++;
			if ((width = va_arg(ap, int)) < 0)
				left = 1, width = -width;
		} else
			while (*f >= '0' && *f <= '9')
				width = width * 10 + *f++ - '0';
		if (*f == '.') {
			precision = 0;
			if (*++f == '*')
				f++, precision = va_arg(ap, int);
			else
				while (*f >= '0' && *f <= '9')
					precision = precision * 10 + *f++ - '0';
		}
		for (;; f++) {
			if (*f == 'l') size++;
			else if (*f == 'h') size--;
			else if (*f == 'j' || *f == 'q') size = 2;
			else if (*f != 'z' && *f != 't' && *f != 'L') break;
		}
		p = prefix;
		zeros = 0;
		s = text;
		length = 0;
		c = *f++;
		switch (c) {
		case 'd': case 'i':
			if (size >= 2)
				v = va_arg(ap, long long);
			else {
				int i = va_arg(ap, int);

				v = size == -1 ? (short)i : size < -1 ? (signed char)i : i;
			}
			if ((long long)v < 0)
				*p++ = '-', v = -v;
			else if (plus)
				*p++ = '+';
			else if (space)
				*p++ = ' ';
			base = 10;
			goto number;
		case 'u': case 'x': case 'X': case 'o': case 'p':
			if (size >= 2 && c != 'p')
				v = va_arg(ap, unsigned long long);
			else {
				unsigned int i = va_arg(ap, unsigned int);

				v = size == -1 ? (unsigned short)i : size < -1 ? (unsigned char)i : i;
			}
			base = c == 'u' ? 10 : c == 'o' ? 8 : 16;
			if ((alternative && base == 16 && v != 0) || c == 'p')
				*p++ = '0', *p++ = c == 'X' ? 'X' : 'x';
		number:
			s = digits(text + sizeof(text), v, base, c == 'X' ? upper : lower);
			length = text + sizeof(text) - s;
			if (alternative && c == 'o' && precision <= length)
				precision = length + 1;
			if (precision < 0) {
				precision = 1;
				if (zero && !left && width - (p - prefix) > 1)
					precision = width - (p - prefix);
			}
			if (precision > length)
				zeros = precision - length;
			break;
		case 'c':
			text[0] = (char)va_arg(ap, int);
			length = 1;
			break;
		case 's':
			if ((s = va_arg(ap, char *)) == NULL)
				s = "(null)";
			while ((precision < 0 || length < precision) && s[length])
				length++;
			break;
#ifndef NO_FLOAT
		case 'e': case 'E': case 'f': case 'F': case 'g': case 'G': {
			unsigned long long d = va_arg(ap, unsigned long long);	/* the processor won't touch infinity as a double */
			unsigned int high = (unsigned int)(d >> 32);

			if (high >> 31)
				*p++ = '-';
			else if (plus)
				*p++ = '+';
			else if (space)
				*p++ = ' ';
			length = real(text, high, (unsigned int)d, precision, c, alternative);
			if (zero && !left && isdigit((unsigned char)text[0]))
				zeros = width - length - (p - prefix);
			break;
		}
#endif
		case 'n':
			*va_arg(ap, int *) = o->count;
			continue;
		case 0:
			f--;
			continue;
		default:
			text[0] = (char)c;
			length = 1;
			break;
		}
		if (zeros < 0)
			zeros = 0;
		width -= length + zeros + (p - prefix);
		if (!left)
			repeat(o, ' ', width);
		for (base = 0; base < p - prefix; base++)
			put(o, prefix[base]);
		repeat(o, '0', zeros);
		while (length-- > 0)
			put(o, *s++);
		if (left)
			repeat(o, ' ', width);
	}
	return o->count;
}

int vsnprintf(char *buffer, size_t size, const char *f, va_list ap)
{
	struct out o;
	int n;

	o.file = NULL;
	o.next = buffer;
	o.end = size ? buffer + size - 1 : buffer;
	o.count = 0;
	n = format(&o, f, ap);
	if (size)
		*o.next = 0;
	return n;
}

int vsprintf(char *buffer, const char *f, va_list ap)
{
	return vsnprintf(buffer, 0x7fffffff - (size_t)buffer, f, ap);
}

int snprintf(char *buffer, size_t size, const char *f, ...)
{
	va_list ap;
	int n;

	va_start(ap, f);
	n = vsnprintf(buffer, size, f, ap);
	va_end(ap);
	return n;
}

int sprintf(char *buffer, const char *f, ...)
{
	va_list ap;
	int n;

	va_start(ap, f);
	n = vsprintf(buffer, f, ap);
	va_end(ap);
	return n;
}
#ifndef NO_FILES

int vfprintf(FILE *file, const char *f, va_list ap)
{
	struct out o;

	o.file = file;
	o.next = o.end = NULL;
	o.count = 0;
	format(&o, f, ap);
	return ferror(file) ? -1 : o.count;
}

int vprintf(const char *f, va_list ap)
{
	return vfprintf(stdout, f, ap);
}

int fprintf(FILE *file, const char *f, ...)
{
	va_list ap;
	int n;

	va_start(ap, f);
	n = vfprintf(file, f, ap);
	va_end(ap);
	return n;
}

int printf(const char *f, ...)
{
	va_list ap;
	int n;

	va_start(ap, f);
	n = vfprintf(stdout, f, ap);
	va_end(ap);
	return n;
}
#endif
