/*
 * More memory for malloc, from Panos. A module of exactly this name takes the place of C_MORECORE in Acorn's library, which goes on
 * until Panos has none left (acorn-32016-notes, issue 32). Panos needs some itself, to read a directory or open a file in store: for
 * example, and doesn't always check that it got it. So this one leaves _panosreserve bytes to Panos, and malloc gives NULL before that.
 */
#include <stdlib.h>

#define PANOS __attribute__((stdcall))
#define HEADER 8	/* bytes before each block: struct header */
#define PIECE 4096	/* from Panos at a time, as Acorn's does */

struct header {		/* as in Acorn's C_ALLOC */
	struct header *next;
	unsigned int units;
};

extern struct header *_allocp;
void acorn_free(void *) __asm__("_free") _ACORN;
/* Not Allocate: Acorn's linker doesn't find ALLOCATE, which its Pascal library calls, after an object of ours that asks for Allocate.
 * Blocks with the tag 0 also stay if the program uses tags, and DeallocateGroup. */
int AllocateWithTag(void *, int, int) PANOS;
int Deallocate(void *) PANOS;

long _panosreserve = 32768;

/* SIZE bytes from Panos, if it can still give the reserve after that */
static struct header *take(unsigned int size)
{
	struct header *block;
	void *reserve;

	if (AllocateWithTag(&block, size, 0) < 0)
		return NULL;
	if (_panosreserve > 0) {
		if (AllocateWithTag(&reserve, _panosreserve, 0) < 0) {
			Deallocate(block);
			return NULL;
		}
		Deallocate(reserve);
	}
	return block;
}

struct header *_morecore(unsigned int units)
{
	struct header *block;

	if (units > 0x1000000)		/* more than any machine has, and the size could overflow */
		return NULL;
	units = (units + PIECE / HEADER - 1) / (PIECE / HEADER) * (PIECE / HEADER);
	if ((block = take(units * HEADER)) == NULL)
		return NULL;
	block->units = units;
	acorn_free(block + 1);
	return _allocp;
}

/* The size of the largest block that malloc could get from Panos now, or 0 */
long _panosfree(void)
{
	unsigned int pieces = 0, step;
	struct header *block;

	for (step = 0x1000000 / PIECE; step; step /= 2)		/* up to 32 MB */
		if ((block = take((pieces + step) * PIECE)) != NULL) {
			Deallocate(block);
			pieces += step;
		}
	return pieces ? (long)pieces * PIECE - HEADER : 0;
}
