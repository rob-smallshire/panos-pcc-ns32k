/* Structures, pointers, strings and the heap: a table of words, a tree, and an interpreter, which switches on bytes */
#include "bench.h"
#ifndef __PCC__
extern char *malloc();
#endif

struct word {
	struct word *next;
	int count;
	char name[12];
};
static struct word *table[64];

struct word *lookup(name)
char *name;
{
	register struct word *w;
	int hash = 0;
	char *p;

	for (p = name; *p; p++)
		hash = hash * 31 + *p;
	hash &= 63;
	for (w = table[hash]; w; w = w->next)
		if (strcmp(w->name, name) == 0) {
			w->count++;
			return w;
		}
	w = (struct word *)malloc(sizeof(struct word));
	strcpy(w->name, name);
	w->count = 1;
	w->next = table[hash];
	return table[hash] = w;
}

int words(n)
int n;
{
	char name[12];
	unsigned seed = 7;
	int i, j, length, most = 0;
	struct word *w;

	for (i = 0; i < n; i++) {
		seed = seed * 1103515245 + 12345;
		length = 3 + (seed >> 16 & 3);
		for (j = 0; j < length; j++)
			name[j] = 'a' + (seed >> (17 + j) & 3);
		name[j] = 0;
		w = lookup(name);
		if (w->count > most)
			most = w->count;
	}
	return most;
}

struct tree {
	struct tree *left, *right;
	int key;
	short balance;
	char used;
};

struct tree *insert(t, key)
struct tree *t;
int key;
{
	if (t == 0) {
		t = (struct tree *)malloc(sizeof(struct tree));
		t->left = t->right = 0;
		t->key = key;
		t->balance = 0;
		t->used = 1;
	} else if (key < t->key) {
		t->left = insert(t->left, key);
		t->balance--;
	} else {
		t->right = insert(t->right, key);
		t->balance++;
	}
	return t;
}

int depth(t)
struct tree *t;
{
	int l, r;

	if (t == 0)
		return 0;
	l = depth(t->left);
	r = depth(t->right);
	return (l > r ? l : r) + 1;
}

/* a loop that counts down from 1000 and adds up */
static char code[] = { 1, 100, 6, 10, 2, 0, 1, 0, 2, 1, 3, 1, 3, 0, 4, 2, 1, 3, 0, 1, 1, 5, 2, 0, 3, 0, 7, 10, 0 };

int interpret()
{
	static int stack[16], variable[4];
	register int *sp = stack;
	register char *pc = code;

	for (;;)
		switch (*pc++) {
		case 0: return variable[1];
		case 1: *sp++ = *pc++; break;
		case 2: variable[*pc++] = *--sp; break;
		case 3: *sp++ = variable[*pc++]; break;
		case 4: --sp; sp[-1] += sp[0]; break;
		case 5: --sp; sp[-1] -= sp[0]; break;
		case 6: sp[-1] *= *pc++; break;
		case 7: if (*--sp) pc = code + *pc; else pc++; break;
		case 8: sp[-1] = -sp[-1]; break;
		}
}

int main()
{
	struct tree *t = 0;
	unsigned seed = 3;
	int i, n;

	START
	n = words(1000);
	REPORT("words", 1000, n)
	START
	for (i = 0; i < 500; i++) {
		seed = seed * 1103515245 + 12345;
		t = insert(t, (int)(seed >> 16 & 0x7fff));
	}
	n = depth(t);
	REPORT("tree", 500, n)
	START
	n = interpret();
	REPORT("interpreter", 1, n)
	return 0;
}
