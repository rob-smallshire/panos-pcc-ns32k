/* malloc leaves memory to Panos, and free and realloc take NULL */
#include <dirent.h>
#include <panos.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct block { struct block *next; char data[92]; };

/* Not Allocate, for which Acorn's linker then wants Panos-lib before the others */
static int available(int size)
{
	void *p;

	return AllocateWithTag(&p, size, 0) >= 0 && Deallocate(p) >= 0;
}

static void use(const char *when)
{
	DIR *dir = opendir("@");
	FILE *f = fopen("store:memtest", "w");

	printf("%s: directory %s, file in store: %s\n", when, dir ? "read" : "not read", f ? "opened" : "not opened");
	if (dir)
		closedir(dir);
	if (f) {
		fclose(f);
		remove("store:memtest");
	}
}

/* All that _panosfree found. At some sizes of the program Panos doesn't give the last 1 KB again */
static char *nearly(long *size)
{
	char *p = malloc(*size);

	return p != NULL ? p : malloc(*size -= 2048);
}

int main(void)
{
	struct block *all = NULL, *b;
	long most, size, less;
	char *p, *q;
	int i;

	p = realloc(NULL, 10);
	free(NULL);
	strcpy(p, "realloc");
	p = realloc(p, 5000);
	q = malloc(8);
	printf("%s of NULL: %s\n", p, q ? "ok" : "failed");
	free(q);
	free(p);

	use("at the start");
	most = _panosfree();
	printf("reserve %ld, for a program %s\n", _panosreserve, most > 300000 && most < 1000000 ? "300 KB or more" : "too little");
	printf("the same again: %d\n", _panosfree() == most);
	printf("one more byte: %s\n", malloc(most + 1) ? "given" : "refused");
	printf("too much: %s\n", malloc(0x7ffffff0) ? "given" : "refused");
	p = nearly(&most);
	printf("all of it: %s\n", p ? "given" : "refused");
	if (p)
		memset(p, 1, most);
	printf("then less: %d, Panos has the reserve: %d\n", _panosfree() < most, available(32768));
	use("with the heap full");
	while ((b = malloc(sizeof *b)) != NULL) {
		b->next = all;
		all = b;
	}
	for (i = 0; i < 100 && all; i++) {		/* opendir and fopen call malloc themselves */
		b = all->next;
		free(all);
		all = b;
	}
	use("and small blocks");
	/* Panos has used some of it for the directory and the file, and at some sizes of this program keeps about 1 KB */
	printf("Panos has the reserve: %d\n", available(28672));

	size = _panosfree();
	_panosreserve = 0;
	less = _panosfree();
	printf("without a reserve: %s\n", less - size >= 24576 ? "more" : "no more");
	p = nearly(&less);
	/* free has given some back to Panos, which may still have that, but in smaller blocks */
	printf("all of it: %s\n", p ? "given" : "refused");
	return 0;
}
