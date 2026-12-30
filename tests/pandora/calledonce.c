/* Static functions called at one place, which PCC puts there */
#include "testio.h"

struct item { struct item *next; int key; char name[8]; };

static struct item items[5];

/* several returns, loops, and changed arguments */
static int find(struct item *l, int key, int *steps)
{
	*steps = 0;
	while (l) {
		if (l->key == key)
			return l->name[0];
		if (l->key > 1000) {
			*steps = -1;
			return -1;
		}
		l = l->next;
		++*steps;
	}
	return 0;
}

/* an array of its own */
static int digits(unsigned int n, char *to)
{
	char buffer[12];
	int i = 0, length;

	do {
		buffer[i++] = n % 10 + '0';
		n /= 10;
	} while (n);
	length = i;
	while (i > 0)
		*to++ = buffer[--i];
	*to = 0;
	return length;
}

/* calls itself, so isn't called once */
static int depth(int n)
{
	int below;

	if (n <= 0)
		return 0;
	below = depth(n / 2);
	return below + 1;
}

/* one inside another, in a loop */
static int inner(int a, int b)
{
	int sum = 0;

	for (; a < b; a++) {
		if (a % 3 == 0)
			continue;
		if (a > 20)
			break;
		sum += a;
	}
	return sum;
}

static int outer(int n)
{
	int i, sum = 0;

	for (i = 0; i < n; i++)
		sum = sum * 3 + inner(i, i * 2);
	return sum;
}

static double mean(double *d, int n)
{
	double sum = 0;
	int i;

	for (i = 0; i < n; i++)
		sum += d[i];
	return n ? sum / n : 0;
}

/* only its address is taken, once */
static int compared(int a, int b)
{
	if (a < b)
		return -1;
	return a > b;
}

int main(void)
{
	static double d[4] = { 1.5, 2.5, 3.5, 6.5 };
	static int keys[4] = { 30, 99, 2000, 10 };
	int (*compare)(int, int) = compared;
	char text[12];
	int i, steps, n;

	for (i = 0; i < 5; i++) {
		items[i].key = i * 10;
		items[i].name[0] = 'a' + i;
		items[i].next = i < 4 ? &items[i + 1] : 0;
	}
	for (i = 0; i < 4; i++) {
		if (i == 2)
			items[3].key = 1001;
		n = find(items, keys[i], &steps);
		show("found", n);
		show("steps", steps);
	}
	for (i = 1; i < 2000000000 / 30; i *= 30) {
		n = digits(i + 7, text);
		show("digits", n * 256 + text[n - 1] + text[0]);
	}
	show("depth", depth(1000));
	show("outer", outer(9));
	show("mean", (int)(mean(d, 4) * 100));
	show("compared", compare(1, 2) * 100 + compare(2, 1) * 10 + compare(2, 2));
	return 0;
}
