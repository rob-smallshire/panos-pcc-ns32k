/* The headers must leave their functions' names to members, labels and variables; and too long a name for a file is refused */
struct parts { unsigned exp : 11; int log, printf, remove, exit; };
#include <errno.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static double twice(double (*function)(double), double x) { return function(x) + function(x); }
static int local(int log) { int floor = log * 2; goto exp; floor = 0; exp: return floor; }
static double inner(double x) { extern double sqrt(double); double cos(double); return sqrt(x) + cos(0); }

int main(void)
{
	static const int lengths[] = { 10, 30, 31, 60, 75, 80, 100, 200, 256 };
	struct parts p = { 1023, 1, 2, 3, 4 };
	int (*out)(const char *, ...) = printf;
	void (*release)(void *) = free;
	char name[300], *text = realloc(0, 20);
	int i;
	FILE *f;

	out("members %d %d %d %d %d\n", p.exp, p.log, p.printf, p.remove, p.exit);
	out("local %d\n", local(21));
	out("pointers %.3f %.3f\n", twice(exp, 1), twice(&floor, 2.5));
	out("inner %.3f\n", inner(16));
	strcpy(text, "allocated"); puts(text); release(text); release(0);
	for (i = 0; i < sizeof lengths / sizeof lengths[0]; i++) {
		memset(name, 'n', lengths[i]); name[lengths[i]] = 0;
		errno = 0; f = fopen(name, "rb"); printf("%d %s %d", lengths[i], f ? "opened" : "NULL", errno == ENAMETOOLONG);
		printf(" %d %d\n", remove(name), rename(name, name));
	}
	strcpy(name, "store:"); memset(name + 6, 'n', 200); name[206] = 0; printf("device %d\n", fopen(name, "w") == NULL);
	return 0;
}
