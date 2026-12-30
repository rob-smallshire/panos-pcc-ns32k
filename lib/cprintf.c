/* Formatted output. Acorn's has no vprintf family and no %lld, and prints %lX wrongly.
 * Its ecvt is wrong after 15 digits, and overflows with the largest numbers. */
#include <stdio.h>
#include <string.h>

struct out {
	FILE *file;		/* or */
	char *next, *end;	/* a buffer */
	int count;
};

static void write(struct out *o, const char *s, int n)
{
	if (n <= 0)
		return;
	o->count += n;
	if (o->file) {
		if (n > 6)
			(void)fwrite(s, 1, n, o->file);
		else
			do
				(void)putc(*s++, o->file);
			while (--n);
		return;
	}
	if (n > o->end - o->next && (n = o->end - o->next) <= 0)
		return;
	memcpy(o->next, s, n);
	o->next += n;
}

static void repeat(struct out *o, const char *sixteen, int n)
{
	for (; n > 16; n -= 16)
		write(o, sixteen, 16);
	write(o, sixteen, n);
}

const char _pairs[] = "0001020304050607080910111213141516171819202122232425262728293031323334353637383940414243444546474849"
	"5051525354555657585960616263646566676869707172737475767778798081828384858687888990919293949596979899";

/* Write a number backwards from end in decimal, and return its start, which is end for 0. Two digits for each division. */
#ifdef __ns32k__
char *_decimal(char *end, unsigned int v)
{
	char *start;

	__asm__("movd 12(fp),r2\n"
	    "	movd 16(fp),r0\n"
	    "	br .Ldec2\n"
	    ".Ldec1:\n"
	    "	movqd 0,r1\n"
	    "	deid 100,r0\n"		/* the remainder in R0, and the quotient in R1 */
	    "	addqd -2,r2\n"
	    "	movw __pairs[r0:w],0(r2)\n"
	    "	movd r1,r0\n"
	    ".Ldec2:\n"
	    "	cmpd r0,99\n"
	    "	bhi .Ldec1\n"
	    "	cmpd r0,9\n"
	    "	bls .Ldec3\n"
	    "	addqd -2,r2\n"
	    "	movw __pairs[r0:w],0(r2)\n"
	    "	br .Ldec4\n"
	    ".Ldec3:\n"
	    "	cmpqd 0,r0\n"
	    "	beq .Ldec4\n"
	    "	addqd -1,r2\n"
	    "	addb 48,r0\n"
	    "	movb r0,0(r2)\n"
	    ".Ldec4:\n"
	    "	movd r2,%0" : "=m" (start) : : "r0", "r1", "r2");
	return start;
}
#else
char *_decimal(char *end, unsigned int v)
{
	for (; v; v /= 10)
		*--end = v % 10 + '0';
	return end;
}
#endif

/* Divide a number, with its low half first, by 1000000000, and return the remainder */
#ifdef __ns32k__
unsigned int _billion(unsigned int *v)
{
	unsigned int rest;

	__asm__("movd 12(fp),r2\n"
	    "	movd 4(r2),r0\n"
	    "	movqd 0,r1\n"
	    "	deid 1000000000,r0\n"
	    "	movd r1,4(r2)\n"
	    "	movd r0,r1\n"		/* the remainder is the high half of the next */
	    "	movd 0(r2),r0\n"
	    "	deid 1000000000,r0\n"
	    "	movd r1,0(r2)\n"
	    "	movd r0,%0" : "=m" (rest) : : "r0", "r1", "r2", "memory");
	return rest;
}
#else
unsigned int _billion(unsigned int *v)
{
	unsigned long long n = (unsigned long long)v[1] << 32 | v[0];
	unsigned int rest = n % 1000000000;

	n /= 1000000000;
	v[0] = (unsigned int)n;
	v[1] = (unsigned int)(n >> 32);
	return rest;
}
#endif

/* The same for 8 and 16, and for numbers of any size */
static char *digits(char *end, unsigned long long v, int base, const char *figures)
{
	unsigned int low;
	char *start;

	while (v > 0xffffffffU) {
		if (base == 10) {
			unsigned int halves[2];

			halves[0] = (unsigned int)v;
			halves[1] = (unsigned int)(v >> 32);
			start = end - 9;
			end = _decimal(end, _billion(halves));
			v = (unsigned long long)halves[1] << 32 | halves[0];
			while (end > start)
				*--end = '0';
		} else {
			*--end = figures[(int)v & (base - 1)];
			v >>= base == 16 ? 4 : 3;
		}
	}
	low = (unsigned int)v;
	if (base == 10)
		return _decimal(end, low);
	if (base == 16)
		for (; low; low >>= 4)
			*--end = figures[low & 15];
	else
		for (; low; low >>= 3)
			*--end = figures[low & 7];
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

/* Add one to the last of the digits from to, before p. first is the power of ten of the first, and it returns what that is then. */
static int roundup(char *to, char *p, int count, int fixed, int first)
{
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
	return first;
}

/*
 * The digits of a number, rounded, to even if it is half way: so many in all, or, if fixed, so many after the point and
 * at least one before it. Returns the power of ten of the first.
 */
static int large(char *to, unsigned int high, unsigned int low, int count, int fixed)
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
	return by >= 5 ? roundup(to, p, count, fixed, first) : first;
}

/*
 * The same for the numbers from 2^-12 to 2^61, and 0, with their whole part in one double word of 64 bits and all of the fraction
 * in another. The rest go to large().
 */
static int decimal(char *to, unsigned int high, unsigned int low, int count, int fixed)
{
	static const unsigned short powers[] = { 1, 10, 100, 1000, 10000 };
	unsigned long long whole, part;
	unsigned int f1, f0, tens;
	int exponent = (high >> 20 & 0x7ff) - 1075, first, n, k;
	char text[24], *s = text + sizeof(text), *p = to;

	if ((high & 0x7fffffff) == 0 && low == 0)
		whole = part = 0;
	else if (exponent < -64 || exponent > 8)
		return large(to, high, low, count, fixed);
	else {
		whole = (unsigned long long)(high & 0xfffff | 0x100000) << 32 | low;
		part = 0;
		if (exponent >= 0)
			whole <<= exponent;
		else if (exponent == -64) {
			part = whole;
			whole = 0;
		} else {
			part = whole << (64 + exponent);
			whole >>= -exponent;
		}
	}
	f1 = (unsigned int)(part >> 32);
	f0 = (unsigned int)part;

#define TIMES(k) { \
	unsigned long long a_ = (unsigned long long)f0 * (k), b_ = (unsigned long long)f1 * (k) + (unsigned int)(a_ >> 32); \
	f0 = (unsigned int)a_; \
	f1 = (unsigned int)b_; \
	tens = (unsigned int)(b_ >> 32); \
}
	s = digits(s, whole, 10, _pairs);
	n = text + sizeof(text) - s;
	first = n - 1;
	if (n == 0) {
		if (fixed || part == 0) {
			*p++ = '0';
			first = 0;
			if (!fixed)
				count--;
		} else {
			first = 0;
			do {
				TIMES(10)
				first--;
			} while (tens == 0);
			*p++ = tens + '0';
			count--;
		}
	} else {
		if (!fixed && (count -= n) < 0) {
			/* fewer digits than there are before the point */
			memcpy(p, s, count += n);
			p[count] = 0;
			s += count;
			if (*s == '5' && !(p[count - 1] & 1)) {
				/* half, or more? */
				while (++s < text + sizeof(text) && *s == '0')
					;
				if (s == text + sizeof(text) && part == 0)
					return first;
				return roundup(to, p + count, count, fixed, first);
			}
			return *s >= '5' ? roundup(to, p + count, count, fixed, first) : first;
		}
		memcpy(p, s, n);
		p += n;
	}
	while (count > 0) {
		if ((f0 | f1) == 0) {
			memset(p, '0', count);
			p += count;
			count = 0;
			break;
		}
		k = count > 4 ? 4 : count;
		TIMES((unsigned int)powers[k])
		count -= k;
		if (k > 2) {
			n = tens / 100;
			tens -= n * 100;
			if (k == 4)
				*p++ = _pairs[2 * n];
			*p++ = _pairs[2 * n + 1];
		}
		if (k > 1)
			*p++ = _pairs[2 * tens];
		*p++ = _pairs[2 * tens + 1];
	}
	*p = 0;
	if (f1 > 0x80000000U || (f1 == 0x80000000U && (f0 || p[-1] & 1)))
		return roundup(to, p, p - to, fixed, first);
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
	} else
		exponent = decimal(figures, high, low, style == 'e' ? precision + 1 : precision, style != 'e');
	d = figures;
	if (exponent < 0 && style == 'f')
		*p++ = '0';			/* with %g: the zeros after the point follow */
	else
		for (i = style == 'e' ? 0 : exponent; i >= 0; i--)
			*p++ = *d++;
	if (precision > 0 || alternative)
		*p++ = '.';
	if (style == 'f')
		for (i = exponent; i < -1; i++)
			*p++ = '0';
	i = strlen(d);
	memcpy(p, d, i);
	p += i;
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
	static const char spaces[] = "                ", noughts[] = "0000000000000000";
	char text[400], prefix[3], *s, *p;
	const char *start;
	int c, left, zero, plus, space, alternative, width, precision, length, size, base, zeros, sign;
	unsigned long long v;

	for (;;) {
		for (start = f; (c = *f) != '%' && c; f++)
			;
		if (f != start)
			write(o, start, f - start);
		if (c == 0)
			break;
		f++;
		/* Most are the plain ones, which need nothing of what follows */
		if (*f == 'd') {
			int i = va_arg(ap, int);

			s = _decimal(text + sizeof(text), i < 0 ? -(unsigned int)i : i);
			if (i == 0)
				*--s = '0';
			else if (i < 0)
				*--s = '-';
			f++;
			write(o, s, text + sizeof(text) - s);
			continue;
		}
		if (*f == 's') {
			if ((s = va_arg(ap, char *)) == NULL)
				s = "(null)";
			f++;
			write(o, s, strlen(s));
			continue;
		}
		if (*f == 'c') {
			text[0] = (char)va_arg(ap, int);
			f++;
			write(o, text, 1);
			continue;
		}
		left = zero = plus = space = alternative = width = size = 0;
		precision = -1;
		if (*f < 'A') {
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
			if (size >= 2) {
				v = va_arg(ap, long long);
				if ((sign = (long long)v < 0) != 0)
					v = -v;
			} else {
				int i = va_arg(ap, int);

				if (size < 0)
					i = size == -1 ? (short)i : (signed char)i;
				if ((sign = i < 0) != 0)
					i = -i;
				v = (unsigned int)i;
			}
			if (sign)
				*p++ = '-';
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
			if (precision < 0)
				length = strlen(s);
			else
				while (length < precision && s[length])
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
			if (zero && !left && text[0] <= '9')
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
		if (width > 0 && !left)
			repeat(o, spaces, width);
		if (p != prefix)
			write(o, prefix, p - prefix);
		if (zeros)
			repeat(o, noughts, zeros);
		write(o, s, length);
		if (width > 0 && left)
			repeat(o, spaces, width);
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
