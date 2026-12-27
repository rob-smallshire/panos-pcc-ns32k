/* Parameters that are pointers to arrays, in a prototype and in the definition that follows it (from panos-mp) */
#include "testio.h"

typedef short row[4];

void both(char a[2][3]);
void open(char a[][3]);
void pointer(char (*a)[3]);
int mixed(char a[2][3]);
int unsized(char (*a)[]);
int deep(int a[2][3][4], int i, int j, int k);
int names(row *a, int n);
int sum(int n, int a[n][n]);
int star(int n, int a[*][*]);
int call(int (*f)(char a[][3]), char a[][3]);
int old(char a[][3], int i);
extern int mixed(char (*)[3]);
struct ops { int (*mixed)(char (*)[3]); };

void both(char a[2][3]) { a[1][2] = 1; }
void open(char a[][3]) { a[1][1] = 2; }
void pointer(char (*a)[3]) { a[1][0] = 3; }
int mixed(char (*a)[3]) { return a[1][0] * 100 + a[1][1] * 10 + a[1][2]; }
int unsized(char (*a)[]) { return (*a)[5]; }
int deep(int a[2][3][4], int i, int j, int k) { return a[i][j][k] + sizeof a[0] + sizeof a[0][0]; }
int names(short a[][4], int n) { return a[n][3]; }
int sum(int n, int a[n][n]) { int i, s = 0; for (i = 0; i < n; i++) s = s * 10 + a[i][i]; return s; }
int star(int n, int a[n][n]) { return a[n - 1][0]; }
int call(int (*f)(char a[][3]), char a[][3]) { return f(a) + 1; }
int old(a, i) char a[][3]; int i; { return a[i][2]; }

int main(void)
{
	static char c[2][3];
	static int d[2][3][4];
	static row r[2] = { { 1, 2, 3, 4 }, { 5, 6, 7, 8 } };
	static int m[3][3] = { { 1, 2, 3 }, { 4, 5, 6 }, { 7, 8, 9 } };
	struct ops ops = { mixed };

	both(c);
	open(c);
	pointer(c);
	d[1][2][3] = 1000;
	show("mixed", mixed(c));
	show("unsized", unsized((char (*)[])c));
	show("deep", deep(d, 1, 2, 3));
	show("names", names(r, 1));
	show("sum", sum(3, m));
	show("star", star(3, m));
	show("call", call(mixed, c));
	show("old", old(c, 1));
	show("ops", ops.mixed(c));
	return 0;
}
