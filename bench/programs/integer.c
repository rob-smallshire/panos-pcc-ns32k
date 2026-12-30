/* Loops, arrays, recursion and bits */
#include "bench.h"
#define SIZE 8191
static char flags[SIZE + 1];

int sieve()
{
	register int i, k;
	int count = 0;

	for (i = 0; i < SIZE; i++)
		flags[i] = 1;
	for (i = 0; i < SIZE; i++)
		if (flags[i]) {
			int prime = i + i + 3;

			for (k = i + prime; k < SIZE; k += prime)
				flags[k] = 0;
			count++;
		}
	return count;
}

static int rows[8], up[15], down[15], found;

int place(column)
int column;
{
	int row;

	for (row = 0; row < 8; row++)
		if (rows[row] == 0 && up[row - column + 7] == 0 && down[row + column] == 0) {
			rows[row] = up[row - column + 7] = down[row + column] = 1;
			if (column == 7)
				found++;
			else
				place(column + 1);
			rows[row] = up[row - column + 7] = down[row + column] = 0;
		}
	return found;
}

int fib(n)
int n;
{
	return n < 2 ? n : fib(n - 1) + fib(n - 2);
}

#define ORDER 20
static int ma[ORDER][ORDER], mb[ORDER][ORDER], mc[ORDER][ORDER];

int matrix()
{
	int i, j, k, sum;

	for (i = 0; i < ORDER; i++)
		for (j = 0; j < ORDER; j++) {
			ma[i][j] = i + j;
			mb[i][j] = i - j;
		}
	for (i = 0; i < ORDER; i++)
		for (j = 0; j < ORDER; j++) {
			sum = 0;
			for (k = 0; k < ORDER; k++)
				sum += ma[i][k] * mb[k][j];
			mc[i][j] = sum;
		}
	return mc[3][4] + mc[ORDER - 1][ORDER - 1];
}

unsigned crc(p, n)
char *p;
int n;
{
	unsigned c = 0xffff;
	int bit;

	while (n--) {
		c ^= *p++ << 8;
		for (bit = 0; bit < 8; bit++)
			if (c & 0x8000)
				c = (c << 1 ^ 0x1021) & 0xffff;
			else
				c = c << 1 & 0xffff;
	}
	return c;
}

static int numbers[1000];

void sort(a, n)		/* Shell's */
int *a, n;
{
	int gap, i, j, t;

	for (gap = n / 2; gap > 0; gap /= 2)
		for (i = gap; i < n; i++)
			for (j = i - gap; j >= 0 && a[j] > a[j + gap]; j -= gap) {
				t = a[j];
				a[j] = a[j + gap];
				a[j + gap] = t;
			}
}

int main()
{
	int i, n = 0;
	unsigned seed = 1;

	START
	for (i = 0; i < 5; i++)
		n = sieve();
	REPORT("sieve", 5, n)
	START
	place(0);
	REPORT("queens", 1, found)
	START
	n = fib(18);
	REPORT("fib", 1, n)
	START
	for (i = 0; i < 2; i++)
		n = matrix();
	REPORT("matrix", 2, n)
	START
	n = crc(flags, 2000);
	REPORT("crc", 1, n)
	for (i = 0; i < 1000; i++) {
		seed = seed * 1103515245 + 12345;
		numbers[i] = seed >> 16 & 0x7fff;
	}
	START
	sort(numbers, 1000);
	REPORT("shellsort", 1, numbers[0] + numbers[500] + numbers[999])
	return 0;
}
