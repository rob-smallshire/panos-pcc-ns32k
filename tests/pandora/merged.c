/* Values that are used once, in the next statement: sums with a scaled index, pointers from the stack, and pointers to pointers */
#include "testio.h"

struct node { struct node *next; int value; short half; unsigned char byte; long long wide; double real; int list[4]; };
struct holder { struct node *node; int *numbers; };
static struct node nodes[5];
int offset, table[8];
long long total;

static int scaled(int k) { int size; size = k * 4; offset += size; return offset; }
static int scaled8(int k, int j) { int size; size = k * 8; offset = j + size; return offset; }
static int *element(int *base, int k) { int *p; p = base + k; *p = k; return p; }
static long long widen(int k) { long long w; w = k * 4; total += w; return total; }

/* Every variable is used after a call, so most of them are in the stack */
static int busy(struct node *a, struct node *b, struct holder *h, int *list, int n, struct node **out, char *text)
{
	int i, sum = 0;

	for (i = 0; i < n; i++) {
		a->value += scaled(i);
		b->half -= i;
		b->byte += 250;
		a->wide += b->wide * i;
		b->real = a->real * 2 + i;
		list[i] = h->node->value + h->numbers[i & 3];
		h->node->list[i & 3] += list[i];
		sum += a->next->value + b->next->list[i & 3] + text[i];
		if (b->byte & 4)
			sum ^= h->node->half;
		if (a->next == b)
			a->next = b->next;
		*out = a->next;
		b->wide += (*out)->value;
		sum += scaled8(i, sum & 3);
	}
	return sum;
}

int main(void)
{
	struct holder h;
	struct node *out;
	int list[8], i;

	for (i = 0; i < 5; i++) {
		nodes[i].next = &nodes[(i + 1) % 5];
		nodes[i].value = i * 100;
		nodes[i].half = -i;
		nodes[i].byte = i;
		nodes[i].wide = (1LL << 33) + i;
		nodes[i].real = i + 0.5;
		nodes[i].list[i & 3] = i;
		show("scaled", scaled(i));
		show("scaled8", scaled8(i, 7));
		show("element", (int)(element(table, i) - table));
		show("widen", (int)widen(i));
	}
	h.node = &nodes[3];
	h.numbers = table;
	show("busy", busy(&nodes[0], &nodes[1], &h, list, 8, &out, "the text"));
	show("again", busy(&nodes[2], &nodes[3], &h, list, 5, &out, "another"));
	show("out", (int)(out - nodes));
	for (i = 0; i < 5; i++) {
		show("value", nodes[i].value);
		show("half", nodes[i].half);
		show("byte", nodes[i].byte);
		show("wide", (int)(nodes[i].wide >> 3));
		show("real", (int)(nodes[i].real * 4));
		show("list", nodes[i].list[0] + nodes[i].list[3] * 3);
	}
	for (i = 0; i < 8; i++)
		show("list", list[i] + table[i]);
	return 0;
}
