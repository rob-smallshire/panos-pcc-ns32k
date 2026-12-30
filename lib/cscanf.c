/* Formatted input. Acorn's knows neither our streams nor %lld. */
#include <ctype.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct in {
	FILE *file;		/* or */
	const char *next;	/* a string */
	int count;
};

static int get(struct in *in)
{
	int c = in->file ? getc(in->file) : *in->next ? (unsigned char)*in->next++ : EOF;

	if (c != EOF)
		in->count++;
	return c;
}

static void back(struct in *in, int c)
{
	if (c == EOF)
		return;
	in->count--;
	if (in->file)
		ungetc(c, in->file);
	else
		in->next--;
}

/* The next character that isn't a space */
static int skip(struct in *in)
{
	int c;

	while (isspace(c = get(in)))
		;
	return c;
}

/* A number's characters, as many as could be part of one. Those too many for the text are read and left out. */
struct number {
	char text[400];
	int length, width;
	unsigned long value;	/* of a whole number, if that is enough */
	int over;
};

static int take(struct in *in, struct number *n, int c)
{
	if (n->length < (int)sizeof n->text - 1)
		n->text[n->length++] = (char)c;
	return --n->width > 0 ? get(in) : EOF - 1;	/* EOF - 1: no more wanted */
}

static int integer(struct in *in, struct number *n, int *base, int c)
{
	int any = 0;
	unsigned int digit;
	unsigned long v = 0, most;

	if (c == '-' || c == '+')
		c = take(in, n, c);
	if (c == '0' && (*base == 0 || *base == 16)) {
		any = 1;
		c = take(in, n, c);
		if (c == 'x' || c == 'X') {
			*base = 16;
			any = 0;
			c = take(in, n, c);
		} else if (*base == 0)
			*base = 8;
	}
	if (*base == 0)
		*base = 10;
	most = ULONG_MAX / *base;
	n->over = 0;
	for (; c >= 0; c = take(in, n, c), any = 1) {
		digit = c - '0';
		if (digit > 9 && (digit = (c | 32) - 'a' + 10) < 10)
			break;
		if (digit >= *base)
			break;
		if (v >= most && (v > most || v * *base > ULONG_MAX - digit))
			n->over = 1;
		v = v * *base + digit;
	}
	n->value = v;
	if (c >= 0)
		back(in, c);
	n->text[n->length] = 0;
	return any;
}

#ifndef NO_FLOAT
static int real(struct in *in, struct number *n, int c)
{
	int any = 0, point = 0;

	if (c == '-' || c == '+')
		c = take(in, n, c);
	for (; isdigit(c) || (c == '.' && !point); c = take(in, n, c))
		if (c == '.')
			point = 1;
		else
			any = 1;
	if (any && (c | 32) == 'e' && c >= 0) {
		any = 0;
		c = take(in, n, c);
		if (c == '-' || c == '+')
			c = take(in, n, c);
		for (; isdigit(c); c = take(in, n, c))
			any = 1;
	}
	if (c >= 0)
		back(in, c);
	n->text[n->length] = 0;
	return any;
}

#endif

static int scan(struct in *in, const char *f, va_list ap)
{
	struct number n;
	char set[256], *to;
	int done = 0, c, quiet, width, size, base, i, no, kind;
	unsigned long v;

	for (; *f; f++) {
		if (isspace((unsigned char)*f)) {
			back(in, skip(in));
			continue;
		}
		if (*f != '%' || f[1] == '%') {
			if (*f == '%') {
				f++;
				c = skip(in);
			} else
				c = get(in);
			if (c != (unsigned char)*f) {
				back(in, c);
				return c == EOF && !done ? EOF : done;
			}
			continue;
		}
		f++;
		if ((quiet = *f == '*') != 0)
			f++;
		for (width = 0; isdigit((unsigned char)*f); f++)
			width = width * 10 + *f - '0';
		size = 4;
		if (*f == 'h') {
			size = 2;
			if (*++f == 'h')
				size = 1, f++;
		} else if (*f == 'l') {
			size = 5;			/* 4 for a whole number, but a double and not a float */
			if (*++f == 'l')
				size = 8, f++;
		} else if (*f == 'L' || *f == 'j') {
			size = 8;
			f++;
		} else if (*f == 'z' || *f == 't')
			f++;
		kind = *f;
		if (kind == 'n') {
			if (!quiet)
				*va_arg(ap, int *) = in->count;
			continue;
		}
		c = kind != 'c' && kind != '[' ? skip(in) : get(in);
		if (c == EOF)
			return done ? done : EOF;
		base = 10;
		switch (kind) {
		case 'i':
			base = 0;
			goto whole;
		case 'o':
			base = 8;
			goto whole;
		case 'p':
		case 'x':
		case 'X':
			base = 16;
		case 'd':
		case 'u':
		whole:
			n.length = 0;
			n.width = width ? width : 0x7fffffff;
			if (!integer(in, &n, &base, c))
				return done;
			if (quiet)
				break;
			if (size == 8) {
				*va_arg(ap, unsigned long long *) = strtoull(n.text, NULL, base);
				done++;
				break;
			}
			/* too large a number gives the limit */
			v = n.value;
			if (kind == 'd' || kind == 'i') {
				if (n.over || v > (unsigned long)LONG_MAX + (*n.text == '-'))
					v = (unsigned long)LONG_MAX + (*n.text == '-');
			} else if (n.over)
				v = ULONG_MAX;
			if (*n.text == '-' && !(n.over && kind != 'd' && kind != 'i'))
				v = -v;
			if (size == 2)
				*va_arg(ap, unsigned short *) = (unsigned short)v;
			else if (size == 1)
				*va_arg(ap, unsigned char *) = (unsigned char)v;
			else
				*va_arg(ap, unsigned int *) = (unsigned int)v;
			done++;
			break;
#ifndef NO_FLOAT
		case 'e': case 'E': case 'f': case 'g': case 'G': {
			double d;

			n.length = 0;
			n.width = width ? width : 0x7fffffff;
			if (!real(in, &n, c))
				return done;
			if (quiet)
				break;
			d = strtod(n.text, NULL);
			if (size == 4)
				*va_arg(ap, float *) = (float)d;
			else
				*va_arg(ap, double *) = d;
			done++;
			break;
		}
#endif
		case 'c':
		case 's':
		case '[':
			if (kind == 'c')
				memset(set, 1, 256);
			else if (kind == 's') {
				memset(set, 1, 256);
				set[' '] = 0;
				memset(set + 9, 0, 5);
			} else {
				f++;
				if ((no = *f == '^') != 0)
					f++;
				memset(set, no, 256);
				do {		/* a ] here is one of the set */
					if (*f == 0)
						return done;
					set[(unsigned char)*f] = !no;
					if (f[1] == '-' && f[2] && f[2] != ']') {
						for (i = (unsigned char)*f; i <= (unsigned char)f[2]; i++)
							set[i] = !no;
						f += 2;
					}
				} while (*++f != ']');
			}
			back(in, c);
			if (width == 0)
				width = kind == 'c' ? 1 : 0x7fffffff;
			to = quiet ? NULL : va_arg(ap, char *);
			for (i = 0; i < width; i++) {
				if ((c = get(in)) == EOF || !set[c]) {
					back(in, c);
					break;
				}
				if (to)
					*to++ = (char)c;
			}
			if (i == 0 || (kind == 'c' && i < width))
				return done;
			if (to) {
				if (kind != 'c')
					*to = 0;
				done++;
			}
			break;
		default:
			return done;
		}
	}
	return done;
}

int vfscanf(FILE *f, const char *format, va_list ap)
{
	struct in in = { f, NULL, 0 };

	return scan(&in, format, ap);
}

int vsscanf(const char *s, const char *format, va_list ap)
{
	struct in in = { NULL, s, 0 };

	return scan(&in, format, ap);
}

int vscanf(const char *format, va_list ap)
{
	return vfscanf(stdin, format, ap);
}

int fscanf(FILE *f, const char *format, ...)
{
	va_list ap;
	int n;

	va_start(ap, format);
	n = vfscanf(f, format, ap);
	va_end(ap);
	return n;
}

int scanf(const char *format, ...)
{
	va_list ap;
	int n;

	va_start(ap, format);
	n = vfscanf(stdin, format, ap);
	va_end(ap);
	return n;
}

int sscanf(const char *s, const char *format, ...)
{
	va_list ap;
	int n;

	va_start(ap, format);
	n = vsscanf(s, format, ap);
	va_end(ap);
	return n;
}
