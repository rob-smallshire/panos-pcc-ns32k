/* Output for tests, the same on the host and on the 32016. */
#ifdef __ns32k__
int putchar(int c);
void clobber(void) __attribute__((no_callee_saved_registers));	/* changes every register */
#else
#include <stdio.h>
#define clobber()
#endif

static void put(const char *s)
{
	while (*s)
		putchar(*s++);
}

static void hex(unsigned v)
{
	int i;

	for (i = 28; i >= 0; i -= 4)
		putchar("0123456789abcdef"[(v >> i) & 15]);
}

static void show(const char *name, int v)
{
	put(name);
	putchar(' ');
	hex((unsigned)v);
	putchar('\n');
}
