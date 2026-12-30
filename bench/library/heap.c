/* malloc and free, in the ways that programs use them. Each check is of what is in the blocks. */
#include "bench.h"
#define LIVE 400
static unsigned seed = 1;
static unsigned *blocks[LIVE], sizes[LIVE];
static long wrong, asked;

static unsigned next(void)
{
	seed = seed * 1103515245 + 12345;
	return seed >> 16 & 0x7fff;
}

/* what most programs ask for: mostly small, some larger */
static unsigned size(void)
{
	unsigned n = next();

	return (n & 15) == 0 ? 256 + (n >> 4) % 1000 : 8 + (n >> 4) % 57;
}

static void get(int i)
{
	sizes[i] = size();
	asked += sizes[i];
	if ((blocks[i] = (unsigned *)malloc(sizes[i])) == 0) {
		printf("no more\n");
		return;
	}
	blocks[i][0] = i;
	blocks[i][sizes[i] / 4 - 1] = i;
}

static void drop(int i)
{
	if (blocks[i][0] != i || blocks[i][sizes[i] / 4 - 1] != i)
		wrong++;
	free(blocks[i]);
	blocks[i] = 0;
}

int main(void)
{
	int i, j;
	char *p, *low, *high;

	START
	for (i = 0; i < 2000; i++)
		free(malloc(32));
	REPORT("same-size", 2000, wrong)

	START
	for (i = 0; i < LIVE; i++)
		get(i);
	REPORT("fill", LIVE, wrong)

	START
	for (i = 0; i < 2000; i++) {
		j = next() % LIVE;
		drop(j);
		get(j);
	}
	REPORT("replace-random", 2000, wrong)

	low = high = (char *)blocks[0];
	for (i = 0; i < LIVE; i++) {
		if ((char *)blocks[i] < low)
			low = (char *)blocks[i];
		if ((char *)blocks[i] + sizes[i] > high)
			high = (char *)blocks[i] + sizes[i];
	}
	for (asked = i = 0; i < LIVE; i++)
		asked += sizes[i];
	printf("@ heap-span-percent 0 1 %ld\n", (long)(high - low) * 100 / asked);

	START
	for (i = 0; i < LIVE; i++)
		drop(i);
	REPORT("free-all", LIVE, wrong)

	START
	for (j = 0; j < 5; j++) {	/* as a stack */
		for (i = 0; i < LIVE; i++)
			get(i);
		for (i = LIVE; --i >= 0; )
			drop(i);
	}
	REPORT("stack-order", 5 * LIVE, wrong)

	START
	for (j = 0; j < 5; j++) {	/* as a queue */
		for (i = 0; i < LIVE; i++)
			get(i);
		for (i = 0; i < LIVE; i++)
			drop(i);
	}
	REPORT("queue-order", 5 * LIVE, wrong)

	START
	for (i = 0; i < 20; i++) {
		p = (char *)malloc(16);
		for (j = 32; j <= 4096; j *= 2)
			p = (char *)realloc(p, j);
		free(p);
	}
	REPORT("realloc-doubling", 20 * 8, wrong)

	START
	for (i = 0; i < 20; i++)
		free(calloc(100, 40));
	REPORT("calloc-4000", 20, wrong)

	START
	for (i = 0; i < 200; i++) {
		p = (char *)malloc(50000);
		if (p == 0)
			wrong++;
		else
			free(p);
	}
	REPORT("large", 200, wrong)
	return 0;
}
