/* What Acorn's C library lacks and few programs need. PCC doesn't, so these are in a file of their own: the linker
 * takes all of a file or none. */
#include <ctype.h>
#include <errno.h>
#include <panos.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <unistd.h>

int _toolong(const char *);	/* in cstdio.c, sets errno */
int _panoserror(int);		/* in csystem.c, sets errno and returns -1 */

int remove(const char *name)
{
	int result;

	if (_toolong(name))
		return -1;
	result = DeleteFile(name, strlen(name));
	return result < 0 ? _panoserror(result) : 0;
}

int unlink(const char *name)
{
	return remove(name);
}

int rename(const char *old, const char *new)
{
	int result;

	if (_toolong(old) || _toolong(new))
		return -1;
	result = RenameFile(old, strlen(old), new, strlen(new));
	return result < 0 ? _panoserror(result) : 0;
}

/* Names of files in memory */
char *tmpnam(char *name)
{
	static char own[L_tmpnam];
	static int number;

	if (name == NULL)
		name = own;
	do
		sprintf(name, "store:t%d", ++number);
	while (access(name, R_OK) == 0);
	return name;
}

int fgetpos(FILE *f, fpos_t *position)
{
	return (*position = ftell(f)) == -1 ? -1 : 0;
}

int fsetpos(FILE *f, const fpos_t *position)
{
	return fseek(f, *position, SEEK_SET);
}

char *gets(char *line)
{
	char *p = line;
	int c;

	while ((c = getchar()) != EOF && c != '\n')
		*p++ = (char)c;
	if (c == EOF && p == line)
		return NULL;
	*p = 0;
	return line;
}

static void (*functions[32])(void);
static int registered;

static void finish(void)
{
	while (registered > 0)
		(*functions[--registered])();
}

int atexit(void (*function)(void))
{
	if (registered == 32)
		return -1;
	_atexit = finish;
	functions[registered++] = function;
	return 0;
}

int raise(int number)
{
	fprintf(stderr, "signal %d\n", number);
	exit(EXIT_FAILURE);
	return 0;
}

static unsigned int seed = 1;

int rand(void)
{
	seed = seed * 1103515245 + 12345;
	return seed >> 16 & RAND_MAX;
}

void srand(unsigned int number)
{
	seed = number;
}

long labs(long n) { return n < 0 ? -n : n; }
long long llabs(long long n) { return n < 0 ? -n : n; }

div_t div(int a, int b)
{
	div_t r;

	r.quot = a / b;
	r.rem = a % b;
	return r;
}

ldiv_t ldiv(long a, long b)
{
	ldiv_t r;

	r.quot = a / b;
	r.rem = a % b;
	return r;
}

char *strtok(char *s, const char *set)
{
	static char *next;
	char *token;

	if (s == NULL)
		s = next;
	if (s == NULL || *(token = s + strspn(s, set)) == 0)
		return next = NULL;
	next = strpbrk(token, set);
	if (next)
		*next++ = 0;
	return token;
}

int strcoll(const char *a, const char *b)
{
	return strcmp(a, b);
}

size_t strxfrm(char *to, const char *from, size_t size)
{
	size_t n = strlen(from);

	if (size) {
		strncpy(to, from, size - 1);
		to[size - 1] = 0;
	}
	return n;
}

int strncasecmp(const char *a, const char *b, size_t n)
{
	int x, y;

	for (; n > 0; n--) {
		x = (unsigned char)*a++;
		y = (unsigned char)*b++;
		if (isupper(x))
			x += 32;
		if (isupper(y))
			y += 32;
		if (x != y)
			return x - y;
		if (x == 0)
			break;
	}
	return 0;
}

int strcasecmp(const char *a, const char *b)
{
	return strncasecmp(a, b, (size_t)-1);
}
