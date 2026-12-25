/* Formatted output. Acorn's has no vprintf family and no %lld, and prints %lX wrongly. */
#include <stdio.h>
#include <string.h>

char *ecvt(double, int, int *, int *), *fcvt(double, int, int *, int *);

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
/* Write a floating point number with %e, %f or %g, without its sign; return its length */
static int real(char *text, double v, int precision, int conversion, int alternative)
{
	char *p = text, *d;
	int point, negative, i, style = conversion | 32, exponent;

	if (precision < 0)
		precision = 6;
	if (precision > 60)
		precision = 60;
	if (style == 'g') {
		if (precision == 0)
			precision = 1;
		d = ecvt(v, precision > 17 ? 17 : precision, &point, &negative);
		exponent = v == 0 ? 0 : point - 1;
		if (exponent < -4 || exponent >= precision)
			style = 'e', precision--;
		else
			style = 'f', precision -= exponent + 1;
	}
	if (style == 'e') {
		d = ecvt(v, precision + 1 > 17 ? 17 : precision + 1, &point, &negative);
		exponent = v == 0 ? 0 : point - 1;
		*p++ = *d ? *d++ : '0';
		if (precision > 0 || alternative)
			*p++ = '.';
		for (i = 0; i < precision; i++)
			*p++ = *d ? *d++ : '0';
	} else {
		d = fcvt(v, precision, &point, &negative);
		if (point <= 0)
			*p++ = '0';
		for (i = 0; i < point; i++)
			*p++ = *d ? *d++ : '0';
		if (precision > 0 || alternative)
			*p++ = '.';
		for (i = 0; i < precision; i++)
			*p++ = point + i < 0 ? '0' : *d ? *d++ : '0';
	}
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
			double d = va_arg(ap, double);

			if (d < 0)
				*p++ = '-', d = -d;
			else if (plus)
				*p++ = '+';
			else if (space)
				*p++ = ' ';
			length = real(text, d, precision, c, alternative);
			if (zero && !left)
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
