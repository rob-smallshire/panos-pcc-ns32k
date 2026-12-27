/* ANSI free and realloc, on Acorn's heap. Acorn's own take NULL for a block, and put it on the free list. */
#include <stdlib.h>
#include <string.h>

void acorn_free(void *) __asm__("_free") _ACORN;

void free(void *p)
{
	if (p)
		acorn_free(p);
}

void *realloc(void *old, size_t size)
{
	size_t had;
	void *new;

	if (old == NULL)
		return malloc(size);
	/* the word before a block is its length in units of 8 bytes, with the 8 before the block */
	had = (((unsigned int *)old)[-1] - 1) * 8;
	if (size <= had)
		return old;
	if ((new = malloc(size)) != NULL) {
		memcpy(new, old, had);
		acorn_free(old);
	}
	return new;
}
