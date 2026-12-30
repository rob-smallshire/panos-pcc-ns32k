/*
 * The functions for memory and strings which use the 32016's string instructions, for every length and alignment, and large pieces of
 * files, which don't go through a stream's buffer. blocks.expected is what this printed on a modern computer:
 *   cc -w -funsigned-char tests/panos/blocks.c && ./a.out
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define ROOM 160
static unsigned char a[ROOM], b[ROOM], want[ROOM], big[9000], back[9000];
static int wrong;

static void check(const char *what, int ok, int from, int to, int n)
{
	if (!ok && wrong++ < 20)
		printf("%s: wrong from %d to %d for %d\n", what, from, to, n);
}

static void fill(unsigned char *p, int seed)
{
	int i;

	for (i = 0; i < ROOM; i++)
		p[i] = i * 7 + seed;
}

static int same(const unsigned char *p, const unsigned char *q)
{
	int i;

	for (i = 0; i < ROOM; i++)
		if (p[i] != q[i])
			return 0;
	return 1;
}

static int sign(int n) { return (n > 0) - (n < 0); }

static void blocks(void)
{
	int from, to, n, i;

	for (from = 8; from < 12; from++)
		for (to = 8; to < 12; to++)
			for (n = 0; n < 40; n++) {
				fill(a, 1); fill(b, 100); fill(want, 100);
				for (i = 0; i < n; i++)
					want[to + i] = a[from + i];
				check("memcpy", memcpy(b + to, a + from, n) == b + to && same(b, want), from, to, n);
			}
	for (from = 8; from < 24; from += 3)
		for (to = 8; to < 24; to++)
			for (n = 0; n < 40; n += 1 + n / 8) {
				fill(a, 1); fill(b, 1); fill(want, 1);
				for (i = 0; i < n; i++)
					want[to + i] = b[from + i];
				check("memmove", memmove(a + to, a + from, n) == a + to && same(a, want), from, to, n);
			}
	for (to = 8; to < 12; to++)
		for (n = 0; n < 80; n++) {
			fill(a, 1); fill(want, 1);
			for (i = 0; i < n; i++)
				want[to + i] = 0xA5;
			check("memset", memset(a + to, 0x3A5, n) == a + to && same(a, want), 0, to, n);
		}
	printf("blocks: %d wrong\n", wrong);
}

static void compare(void)
{
	int from, to, n, at;

	for (from = 8; from < 12; from++)
		for (to = 8; to < 12; to++)
			for (n = 0; n < 20; n++) {
				memset(a, 'x', ROOM);
				memset(b, 'x', ROOM);
				a[from + n] = 'y';	/* after the end, and before the start */
				a[from - 1] = 'y';
				check("memcmp, equal", memcmp(a + from, b + to, n) == 0, from, to, n);
				for (at = 0; at < n; at++) {
					a[from + at] = 200;
					b[to + n - 1] = at == n - 1 ? 'x' : 255;	/* the first that differs decides */
					check("memcmp, more", sign(memcmp(a + from, b + to, n)) == 1, from, to, n);
					check("memcmp, less", sign(memcmp(b + to, a + from, n)) == -1, from, to, n);
					a[from + at] = 'x';
					b[to + n - 1] = 'x';
				}
			}
	printf("compare: %d wrong\n", wrong);
}

static void strings(void)
{
	char *s = (char *)a + 8, *t = (char *)b + 8;
	int n, at, k;

	for (at = 0; at < 4; at++, s++)
		for (n = 0; n < 40; n++) {
			memset(a, 'x', ROOM);
			memset(b, 'z', ROOM);
			s[n] = 0;
			check("strlen", strlen(s) == n, at, 0, n);
			check("strcpy", strcpy(t, s) == t && memcmp(t, s, n + 1) == 0 && t[-1] == 'z' && t[n + 1] == 'z', at, 0, n);
			check("strcmp, equal", strcmp(s, t) == 0, at, 0, n);
			t[n] = 'a';
			t[n + 1] = 0;
			check("strcmp, longer", strcmp(s, t) < 0 && strcmp(t, s) > 0, at, 0, n);
			for (k = 0; k < n; k++) {
				t[k] = 200;
				check("strcmp, less", strcmp(s, t) < 0 && strcmp(t, s) > 0, at, k, n);
				check("memchr", memchr(t, 0x7c8, n) == t + k && memchr(t, 200, k) == NULL, at, k, n);
				t[k] = 'x';
			}
		}
	printf("strings: %d wrong\n", wrong);
}

static void memory(void)
{
	unsigned char *p;
	int i, n, dirty = 0;

	for (n = 1; n < 3000; n = n * 2 + 1) {
		p = malloc(n);
		memset(p, 255, n);
		free(p);
		p = calloc(1, n);
		for (i = 0; i < n; i++)
			dirty += p[i] != 0;
		free(p);
	}
	p = calloc((size_t)-1 / 2, 3);
	printf("calloc: %d not zero, too much: %s\n", dirty, p ? "given" : "refused");
}

static void files(void)
{
	static const int sizes[] = { 1, 1023, 1024, 1025, 3000, 5, 2048 };
	int i, at, n, status;
	FILE *f;

	for (i = 0; i < (int)sizeof big; i++)
		big[i] = i * 31 + (i >> 8);
	f = fopen("blktmp", "wb");
	for (at = i = 0; i < 7; at += sizes[i++])
		if (fwrite(big + at, 1, sizes[i], f) != sizes[i])
			printf("not written: %d\n", sizes[i]);
	status = fclose(f);
	printf("written %d: %d\n", at, status);
	f = fopen("blktmp", "rb");
	for (at = 0, i = 6; (n = fread(back + at, 1, sizes[i], f)) > 0; at += n, i = i ? i - 1 : 6)
		printf(" %d", n);
	printf("\nread %d, eof %d, error %d, same %d\n", at, !!feof(f), !!ferror(f), memcmp(big, back, at) == 0);
	printf("seek %d", fseek(f, 100L, SEEK_SET));
	memset(back, 0, sizeof back);
	n = getc(f);
	printf(" %d", n == big[100]);
	n = fread(back, 4, 500, f);
	printf(" %d", n);
	printf(" %d tell %ld", memcmp(back, big + 101, 2000) == 0, ftell(f));
	n = fread(back, 1, 9000, f);
	printf(" beyond %d eof %d\n", n, !!feof(f));
	fclose(f);
	f = fopen("blktmp", "r+b");
	putc('!', f);
	fseek(f, 2000L, SEEK_SET);
	fwrite(big, 1, 1500, f);
	fseek(f, 0L, SEEK_CUR);
	n = getc(f);
	printf("update %d", n == big[3500]);
	rewind(f);
	n = fread(back, 1, 5000, f);
	printf(" %d %d %d %d %d\n", n, back[0] == '!', memcmp(back + 1, big + 1, 1999) == 0, memcmp(back + 2000, big, 1500) == 0,
	    memcmp(back + 3500, big + 3500, 1500) == 0);
	fclose(f);
	f = fopen("blktmp", "ab");
	fwrite(big, 1, 2000, f);
	fclose(f);
	f = fopen("blktmp", "rb");
	n = fread(back, 1, 9000, f);
	fseek(f, -2000L, SEEK_END);
	printf("append %d", ftell(f) == (long)at);
	n = fread(back, 1, 9000, f);
	printf(" %d %d", n, memcmp(back, big, 2000) == 0);
	printf(" write to a reader: %d\n", (int)fwrite(big, 1, 2000, f));
	fclose(f);
	remove("blktmp");
}

int main(void)
{
	blocks();
	compare();
	strings();
	memory();
	files();
	return 0;
}
