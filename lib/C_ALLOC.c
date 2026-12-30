/*
 * malloc, free, realloc and calloc. A module of exactly this name takes the place of C_ALLOC in Acorn's library, for Acorn's functions and
 * for code by other compilers too, so that there is one heap.
 *
 * A block has a word before it with its size, a multiple of 4 that includes this word, and two flags. A free block also has its size in
 * its last word, so that its neighbours find it when they are freed, and is in a list of blocks of about the same size. Small blocks go
 * first to a stack for each size, from which malloc takes them back at once. Those still count as used, until memory runs out and they
 * are joined with their neighbours. New small blocks are cut from the front of the current block, which counts as used too. Memory comes from Panos in pieces of 4 KB or more, and goes back when nothing in a piece is used.
 */
#include <stdlib.h>
#include <string.h>

typedef unsigned long word;
#define WORD sizeof(word)

struct chunk {
	word head;		/* size, and flags */
#define USED 1
#define PREVUSED 2		/* the block before this one is used, or there is none */
#define FLAGS 3
	struct chunk *next;	/* only in a free block, and next in a stack */
	struct chunk **prev;	/* what points to this one */
};
#define SIZE(c) ((c)->head & ~(word)FLAGS)
#define AT(c, n) ((struct chunk *)((char *)(c) + (n)))
#define LEAST (4 * WORD)	/* a free block has the structure, and its size at the end */
#define TOSIZE(n) (((n) + 2 * WORD - 1) & ~(WORD - 1))

/* Each piece starts with an unused word, which puts its first block at a multiple of 8, and ends with this */
struct end {
	word head;		/* USED, and no size */
	char *piece;
};
#define EXTRA (WORD + sizeof(struct end))
#define LEASTPIECE 256		/* pieces are multiples of this, less the 8 bytes that Panos has before each */

#define SMALL 32		/* sizes below this many words have a stack, and a list, for each */
#define LISTS 96
static struct chunk *stacks[SMALL], *lists[LISTS], *spare;
static struct chunk *current;
static word left;		/* the size of the current block, or 0 */
static unsigned int full[LISTS / 32];	/* a bit for each list that may have a block */
static word total;

#ifdef HEAPTEST
void *getpiece(word);
void givepiece(void *);
#else
#define PANOS __attribute__((stdcall))
/* Not Allocate: Acorn's linker doesn't find ALLOCATE, which its Pascal library calls, after an object of ours that asks for Allocate.
 * Blocks with the tag 0 also stay if the program uses tags, and DeallocateGroup. */
int AllocateWithTag(void *, int, int) PANOS;
int Deallocate(void *) PANOS;

/* Panos needs some memory itself, to read a directory or open a file in store: for example, and doesn't always check that it got it
 * (acorn-32016-notes, issue 32). So malloc gives NULL before Panos has less than this. */
long _panosreserve = 32768;

/* SIZE bytes from Panos, if it can still give the reserve after that */
static void *getpiece(word size)
{
	void *piece, *reserve;

	if (AllocateWithTag(&piece, size, 0) < 0)
		return NULL;
	if (_panosreserve > 0) {
		if (AllocateWithTag(&reserve, _panosreserve, 0) < 0) {
			Deallocate(piece);
			return NULL;
		}
		Deallocate(reserve);
	}
	return piece;
}

static void givepiece(void *piece)
{
	Deallocate(piece);
}

/* The size of the largest block that malloc could get from Panos now, or 0 */
long _panosfree(void)
{
	word pieces = 0, step;
	void *piece;

	for (step = 0x1000000 / LEASTPIECE; step; step /= 2)		/* up to 32 MB */
		if ((piece = getpiece((pieces + step) * LEASTPIECE - 8)) != NULL) {
			Deallocate(piece);
			pieces += step;
		}
	return pieces ? (long)(pieces * LEASTPIECE - 8 - EXTRA - WORD) : 0;
}
#endif

/* The list for blocks of a size: four for each power of two */
static unsigned int listof(word size)
{
	unsigned int i;

	size /= WORD;
	if (size < SMALL)
		return size;
	for (i = SMALL - 4, size /= SMALL / 4; size > 7; size /= 2)
		i += 4;
	i += size;
	return i < LISTS ? i : LISTS - 1;
}

static void insert(struct chunk *c, word size)
{
	unsigned int i = listof(size);
	struct chunk **list = &lists[i], *next = *list;

	*(word *)((char *)c + size - WORD) = size;
	c->next = next;
	if (next)
		next->prev = &c->next;
	c->prev = list;
	*list = c;
#ifdef __ns32k__
	__asm__("sbitd %1,%0" : "+m" (full[0]) : "r" (i));	/* the bit can be in any of them */
#else
	full[i / 32] |= 1u << (i & 31);
#endif
}

#define REMOVE(c) { struct chunk *n_ = (c)->next, **p_ = (c)->prev; if ((*p_ = n_) != NULL) n_->prev = p_; }

/* Join a block with free neighbours, and put it in a list */
static void release(struct chunk *c)
{
	word size = SIZE(c);
	struct chunk *next = AT(c, size);

	if (!(c->head & PREVUSED)) {
		word before = ((word *)c)[-1];

		c = (struct chunk *)((char *)c - before);
		size += before;
		REMOVE(c)
	}
	if (!(next->head & USED)) {
		size += SIZE(next);
		REMOVE(next)
		next = AT(c, size);
	}
	c->head = size | PREVUSED;
	next->head &= ~(word)PREVUSED;
	if (SIZE(next) == 0 && ((struct end *)next)->piece == (char *)c - WORD) {
		/* All of a piece: keep the largest, for a program that takes and frees the same again, as Panos takes long */
		if (spare != NULL) {
			struct chunk *other = spare;

			if (SIZE(other) < size) {
				REMOVE(other)
				spare = c;
				insert(c, size);
				c = other;
				size = SIZE(c);
			}
			total -= size;
			givepiece((char *)c - WORD);
			return;
		}
		spare = c;
	}
	insert(c, size);
}

/* Empty the stacks, and give up the current block. Is there anything new in the lists? */
static int join(void)
{
	struct chunk *c, **stack;
	int any = 0;

	if (left) {
		left = 0;
		release(current);
		any = 1;
	}

	for (stack = stacks; stack < &stacks[SMALL]; stack++)
		while ((c = *stack) != NULL) {
			*stack = c->next;
			release(c);
			any = 1;
		}
	return any;
}

/* A free block of at least that size, or NULL. Those of its own list may be too small, and the others are not. */
static struct chunk *find(word size)
{
	unsigned int i = listof(size), bits;
	int n;
	struct chunk *c, *best;
	word had, least;

	if (i >= SMALL) {
		best = NULL;
		least = ~(word)0;
		for (n = 0, c = lists[i]; c && n < 20; c = c->next, n++)
			if ((had = c->head) >= size && had < least) {
				best = c;
				least = had;
			}
		if (best)
			return best;
		if (i == LISTS - 1) {
			while (c && c->head < size)
				c = c->next;
			return c;
		}
		i++;
	}
	bits = full[i / 32] & ~0u << (i & 31);
	for (i &= ~31; ; ) {
		while (bits) {
#ifdef __ns32k__
			n = 0;
			__asm__("ffsd %1,%0" : "+r" (n) : "g" (bits));
#else
			for (n = 0; !(bits >> n & 1); n++)
				;
#endif
			if ((c = lists[i + n]) != NULL)
				return c;
			bits &= ~(1u << n);
			full[i / 32] &= ~(1u << n);
		}
		if ((i += 32) >= LISTS)
			return NULL;
		bits = full[i / 32];
	}
}

/* Another piece, with a block of that size at least: a quarter of what there is, as Panos takes long */
static int more(word size)
{
	word n = total / 4;
	char *piece;
	struct chunk *c;
	struct end *end;

	if (n > 32768)
		n = 32768;
	if (n < size)
		n = size;
	/* Panos has 8 bytes before each block: make it 4 KB with them */
	n = ((n + EXTRA + 8 + 4095) & ~(word)4095) - 8;
	if ((piece = getpiece(n)) == NULL) {
		n = ((size + EXTRA + 8 + LEASTPIECE - 1) & ~(word)(LEASTPIECE - 1)) - 8;
		if ((piece = getpiece(n)) == NULL)
			return 0;
	}
	c = (struct chunk *)(piece + WORD);
	n -= EXTRA;
	total += n;
	c->head = n | PREVUSED;
	end = (struct end *)AT(c, n);
	end->head = USED;
	end->piece = piece;
	insert(c, n);
	return 1;
}

/* Use only so much of a block, if the rest is worth having */
static void cut(struct chunk *c, word size)
{
	word rest = SIZE(c) - size;
	struct chunk *next;

	if (rest < LEAST)
		return;
	c->head -= rest;
	next = AT(c, size);
	next->head = rest | USED | PREVUSED;
	release(next);
}

/* Cut so much from the front of the current block, which has more */
static void *carve(word size)
{
	struct chunk *c = current, *next = AT(c, size);
	word rest = left - size;

	c->head -= rest;
	next->head = rest | USED | PREVUSED;
	current = next;
	left = rest;
	return &c->next;
}

static void *get(word n)
{
	word size = TOSIZE(n), rest;
	struct chunk *c, *next;

	if (n > 0x1000000)		/* more than any machine has, and the size could overflow */
		return NULL;
	if (size < LEAST)
		size = LEAST;
	while ((c = find(size)) == NULL) {
		if (left >= size + LEAST)
			return carve(size);
		if (!join() && !more(size))
			return NULL;
	}
	REMOVE(c)
	if (c == spare)
		spare = NULL;
	rest = c->head - PREVUSED - size;
	next = AT(c, size);
	if (rest < LEAST) {
		c->head |= USED;
		next = AT(next, rest);
		next->head |= PREVUSED;
	} else if (rest <= left) {
		c->head = size | USED | PREVUSED;
		next->head = rest | PREVUSED;
		insert(next, rest);
	} else {
		/* the larger one is the current block from now on */
		struct chunk *old = current;
		word had = left;

		c->head = size | USED | PREVUSED;
		next->head = rest | USED | PREVUSED;
		current = next;
		left = rest;
		next = AT(next, rest);
		next->head |= PREVUSED;
		if (had)
			release(old);
	}
	return &c->next;
}

void *malloc(size_t n)
{
	struct chunk *c, **stack;

	if (n <= (SMALL - 2) * WORD) {		/* so that it is below SMALL words with the header */
		n = (n + WORD - 1) & ~(WORD - 1);
		if (n < LEAST - WORD)
			n = LEAST - WORD;
		stack = (struct chunk **)((char *)(stacks + 1) + n);
		if ((c = *stack) != NULL) {
			*stack = c->next;
			return &c->next;
		}
		if (left >= n + WORD + LEAST)
			return carve(n + WORD);
	}
	return get(n);
}

void free(void *p)
{
	struct chunk *c, **stack;
	word size;

	if (p == NULL)
		return;
	c = (struct chunk *)((word *)p - 1);
	size = SIZE(c);
	if (size < SMALL * WORD) {
		stack = (struct chunk **)((char *)stacks + size);
		c->next = *stack;
		*stack = c;
	} else
		release(c);
}

void *realloc(void *old, size_t n)
{
	struct chunk *c, *next;
	word size, had;
	void *new;

	if (old == NULL)
		return malloc(n);
	if (n > 0x1000000)
		return NULL;
	size = TOSIZE(n);
	if (size < LEAST)
		size = LEAST;
	c = (struct chunk *)((word *)old - 1);
	had = SIZE(c);
	if (size > had) {
		/* into the next block, if that is free */
		next = AT(c, had);
		if (next == current && had + left >= size + LEAST) {
			size -= had;
			carve(size);
			c->head += size;
			return old;
		}
		if ((next->head & USED) || had + SIZE(next) < size) {
			if ((new = malloc(n)) != NULL) {
				memcpy(new, old, had - WORD);
				free(old);
			}
			return new;
		}
		REMOVE(next)
		c->head += SIZE(next);
		next = AT(c, SIZE(c));
		next->head |= PREVUSED;
	}
	cut(c, size);
	return old;
}

void *calloc(size_t n, size_t size)
{
	size_t all = n * size;
	void *p;

	if (size && all / size != n)
		return NULL;
	if ((p = malloc(all)) != NULL)
		memset(p, 0, all);
	return p;
}

void cfree(void *p)
{
	free(p);
}
