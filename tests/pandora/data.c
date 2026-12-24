/* Structures, unions, bit-fields, arrays, pointers and initialisers */
#include "testio.h"

struct tiny { char c; }; struct three { char c[3]; }; struct pt { int x, y; };
struct odd { short s; char c[5]; }; struct big { int a[20]; char tail[3]; };
struct node { struct node *next; int v; }; struct bits { unsigned a:3; int b:5; unsigned c:11; int d:13; unsigned e:1; };
union u { int i; unsigned char c[4]; short s[2]; };

static struct pt mkpt(int x, int y) { struct pt p; p.x = x; p.y = y; return p; }
static struct tiny mktiny(int c) { struct tiny t; t.c = c; return t; }
static struct big mkbig(int k) { struct big b; int i; for (i = 0; i < 20; i++) b.a[i] = i * k; b.tail[0] = k; b.tail[1] = k+1; b.tail[2] = k+2; return b; }
static int sumbig(int before, struct big b, int after) { int i, s = before * 1000 + after; for (i = 0; i < 20; i++) s += b.a[i]; b.a[0] = 99; return s + b.tail[0] + b.tail[1] * 2 + b.tail[2] * 3; }
static int sumodd(struct odd o, struct three t, struct tiny y, struct pt p) { return o.s + o.c[0] + o.c[4] * 2 + t.c[0] + t.c[2] * 3 + y.c * 5 + p.x * 7 + p.y; }
static int twopts(struct pt a, struct pt b) { int s = a.x * 27 + a.y * 9 + b.x * 3 + b.y; a.x = b.x = 0; return s; }
static struct pt swap(struct pt p) { int t = p.x; p.x = p.y; p.y = t; return p; } static struct pt other(int x, int y) { struct pt p; p.x = y; p.y = x; return p; }
static int add(int a, int b) { return a + b; } static int sub(int a, int b) { return a - b; } static int mul(int a, int b) { return a * b; }
static int (*const ops[])(int, int) = { add, sub, mul };
struct op { const char *name; int (*fn)(int, int); } optab[] = { { "add", add }, { "sub", sub }, { "mul", mul } };
static int apply(int (*f)(int, int), int a, int b) { return f(a, b); }
static int (*choose(int i))(int, int) { return ops[i]; }
static int matrix[3][4] = { { 1, 2, 3, 4 }, { 5, 6 }, { 9, 10, 11, 12 } };
static int *mid = &matrix[1][1]; static char text[] = "hello"; static const char *names[] = { "zero", "one", "two" };
int global = 42; int uninit; short sh[4] = { -1, 2, -3, 4 }; static struct pt pts[2] = { { 1, 2 }, { 3, 4 } }; struct pt *second = pts + 1;
static struct big ga, gb; static struct bits gbits;
#ifdef __ns32k__
static int total(int n, ...) { int *p = &n + 1, s = 0; while (n--) s += *p++; return s; }
#else
#include <stdarg.h>
static int total(int n, ...) { va_list p; int s = 0; va_start(p, n); while (n--) s += va_arg(p, int); va_end(p); return s; }
#endif

int main(void)
{
	struct pt p, q, *pp; struct odd o, o2; struct three t; struct tiny y; struct node n[5], *np; struct bits b; union u u; int i, j; int *ip; char *cp; short *sp;

	p = mkpt(3, 4); q = p; q.x += 10; pp = &q; show("pt", p.x * 1000 + pp->x * 10 + pp->y); show("ret", mkpt(5, 6).y);
	y = mktiny(65); show("tiny", y.c);
	ga = mkbig(3); gb = ga; ga.a[5] = 0; show("big", gb.a[5] + gb.a[19] + gb.tail[2]); show("sumbig", sumbig(7, gb, 9)); show("sumbig", sumbig(1, mkbig(2), 3)); show("kept", gb.a[0]);
	o.s = -5; for (i = 0; i < 5; i++) o.c[i] = i + 1; o2 = o; t.c[0] = 1; t.c[1] = 2; t.c[2] = 3; show("odd", sumodd(o2, t, y, p));
	for (i = 0; i < 5; i++) { n[i].v = i * i; n[i].next = i < 4 ? &n[i+1] : 0; } for (np = n, j = 0; np; np = np->next) j += np->v; show("list", j);
	b.a = 5; b.b = -7; b.c = 1500; b.d = -3000; b.e = 1; show("bits", b.a * 3 + b.b * 5 + b.c * 7 + b.d * 11 + b.e); b.c += 300; b.b--; b.a ^= 7; show("bits", b.c * 100 + b.b * 10 + b.a); gbits = b; gbits.d = b.d >> 2; show("gbits", gbits.d + gbits.c);
	u.i = 0x12345678; show("union", u.c[0] * 256 + u.c[3]); u.s[1] = -2; show("union", u.i);
	for (i = 0; i < 3; i++) { show("ops", ops[i](7, 5)); show(optab[i].name, optab[i].fn(20, 6)); show("apply", apply(choose(i), 9, 2)); } show("cond fn", (global ? add : sub)(1, 2));
	for (i = 0, j = 0; i < 3; i++) for (int k = 0; k < 4; k++) j = j * 3 + matrix[i][k]; show("matrix", j);
	show("mid", *mid + mid[3]); show("text", text[1] * 256 + sizeof(text)); put(names[2]); putchar('\n'); show("sh", sh[0] + sh[2] * 10); show("second", second->x + second[-1].y);
	ip = &matrix[0][0]; ip += 5; show("ptr", *ip++ * 100 + *ip); show("diff", &matrix[2][1] - ip); *--ip = 77; show("store", matrix[1][1]); cp = text; *cp++ = 'j'; cp[3] = 'y'; put(text); putchar('\n'); sp = sh + 3; *sp-- += 5; show("short", sh[3] * 10 + *sp);
	uninit += 5; global *= 2; show("glob", global + uninit); show("total", total(4, 10, 20, 30, 40)); { static int count = 3; count++; show("static", count); } { char local[300]; for (i = 0; i < 300; i++) local[i] = i; for (i = j = 0; i < 300; i++) j += local[i]; show("local", j); }
	show("two calls", mkpt(1, 2).x * 1000 + mkpt(3, 4).y * 100 + twopts(mkpt(5, 6), mkpt(7, 8)));
	p = mkpt(8, 9); p = swap(p); show("swap", p.x * 10 + p.y); p = swap(swap(mkpt(1, 2))); show("nested", p.x * 10 + p.y); show("fn", (i ? mkpt : other)(3, 5).y);
	i = 2; pts[i - 1].y = 8; pts[0] = pts[i - 1]; show("pts", pts[0].x * 10 + pts[0].y); matrix[i][i] += i; matrix[i][i]++; show("elem", matrix[2][2]); show("neg", (&matrix[2][0])[-i]);
	return 0;
}
