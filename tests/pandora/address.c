/* The address of a function or a variable is true as a condition */
#include "testio.h"

int one(void) { return 1; }
int two(void) { return 2; }
extern int later, table[];
int (*chosen)(void) = one ? two : one;
int *address = &later ? &later : 0;

int main(void)
{
	int no = 0, *none = 0;

	show("function", one ? 11 : 22);
	show("variable", &later ? 11 : 22);
	show("array", table ? 11 : 22);
	show("element", &table[1] ? 11 : 22);
	show("string", "s" ? 11 : 22);
	show("not", !one ? 11 : 22);
	show("not not", !!&later ? 11 : 22);
	show("compared", one != 0 ? 11 : 22);
	show("sum", (one ? 1 : 2) + 1);
	show("value", !one * 10 + !!one);
	show("call", (one ? one : two)() * 10 + chosen());
	show("and", (one && no) * 10 + (one && later));
	show("or", (one || no) * 10 + (no || &later));
	show("elvis", (one ?: two)());
	show("elvis array", *(table ?: none));
	show("elvis null", *(none ?: table));
	show("initialiser", address == &later);
	if (one) show("if", 1); else show("if", 0);
	if (!&later) show("if not", 1); else show("if not", 0);
	while (!one) show("while", 1);
	return 0;
}

int later = 5, table[2] = { 6, 7 };
