/*
 * Variables in registers during calls: of Acorn's library, of Panos, and back from them and from PCC's library to the
 * program; and setjmp. Compiled with --keep-registers and without, as the library must do for both.
 */
#include <setjmp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static jmp_buf back;
static int calls;

/* Uses many registers, so that a caller which relies on them would notice if they weren't kept */
static int busy(int n)
{
	int a = n, b = n + 1, c = n + 2, d = n + 3, e = n + 4, f = n + 5, i;

	for (i = 0; i < 4; i++) {
		a += b * c; b ^= d + e; c -= f; d += a & 15; e ^= b; f += c - d;
	}
	calls++;
	return a + b + c + d + e + f;
}

static int descending(const void *a, const void *b)
{
	int x = *(const int *)a, y = *(const int *)b;

	busy(x);
	return x < y ? 1 : x > y ? -1 : 0;
}

static int strings(int n)
{
	char text[80], *copy;
	int i, total = n, longest = 0, words = 0;

	for (i = 0; i < 8; i++) {
		strcpy(text, "word");
		strcat(text, i & 1 ? "s and more" : "");
		copy = malloc(strlen(text) + 1);
		strcpy(copy, text);
		total += (int)strlen(copy) * (i + 1);
		if ((int)strlen(copy) > longest)
			longest = strlen(copy);
		words += strcmp(copy, "word") == 0;
		free(copy);
	}
	return total * 100 + longest * 10 + words;
}

static void leap(int depth, int value)
{
	int here = busy(depth) & 1, there = depth * 3;

	if (depth == 0)
		longjmp(back, value);
	leap(depth - 1, value + here - here);
	calls += there;
}

/* The variables that are not changed after setjmp must be right when it returns again */
static int protected(int a, int b)
{
	int c = a * b, d = a - b;
	volatile int times = 0;
	int result = setjmp(back);

	if (result < 4) {
		times++;
		leap(result + 2, result + 1);
	}
	return a + b * 10 + c * 100 + d * 1000 + result * 10000 + times;
}

static int outer(int n)
{
	int a = n + 1, b = n + 2, c = n + 3, d = n + 4, s = 0, i;

	for (i = 0; i < 3; i++) {
		s += protected(a, b);
		a += d; b += c; c ^= s; d++;
	}
	return s ^ a ^ b ^ c ^ d;
}

static void last(void)
{
	int a = busy(1), b = busy(2);

	printf("last %d\n", a + b);
}

static void first(void)
{
	int a = busy(3), b = busy(4);

	printf("first %d\n", a + b);
}

int main(void)
{
	static int numbers[40];
	int i, a = 1, b = 2, c = 3, d = 4, *found, key = 9;
	char line[60];

	atexit(last);
	atexit(first);
	for (i = 0; i < 40; i++)
		numbers[i] = i * 7 % 40;
	qsort(numbers, 40, sizeof numbers[0], descending);
	for (i = 0; i < 40; i++)
		if (numbers[i] != 39 - i)
			printf("wrong at %d: %d\n", i, numbers[i]);
	found = bsearch(&key, numbers, 40, sizeof numbers[0], descending);
	printf("found %d\n", (int)(found - numbers));
	for (i = 0; i < 3; i++) {
		sprintf(line, "%d %s %.2f", a, "text", b + 0.5);
		printf("%s, %d\n", line, strings(c));
		a += strings(i); b += outer(i) & 15; c ^= a; d += (int)strlen(line) + (time(NULL) == 0) + (int)strtol("12", NULL, 10);
	}
	printf("outer %d\n", outer(5));
	printf("%d %d %d %d, %s calls\n", a, b, c, d, calls > 100 ? "many" : "few");
	return 0;
}
