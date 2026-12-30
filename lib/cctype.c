/* <ctype.h>: a table, which the macros use directly */
#include <ctype.h>

#define U 1
#define L 2
#define D 4
#define S 8	/* white space */
#define P 16	/* punctuation */
#define C 32	/* control */
#define X 64	/* hexadecimal letter */
#define B 128	/* the space */

const unsigned char _ctype[257] = {
	0,	/* EOF */
	C, C, C, C, C, C, C, C, C, C|S, C|S, C|S, C|S, C|S, C, C,
	C, C, C, C, C, C, C, C, C, C, C, C, C, C, C, C,
	S|B, P, P, P, P, P, P, P, P, P, P, P, P, P, P, P,
	D, D, D, D, D, D, D, D, D, D, P, P, P, P, P, P,
	P, U|X, U|X, U|X, U|X, U|X, U|X, U, U, U, U, U, U, U, U, U,
	U, U, U, U, U, U, U, U, U, U, U, P, P, P, P, P,
	P, L|X, L|X, L|X, L|X, L|X, L|X, L, L, L, L, L, L, L, L, L,
	L, L, L, L, L, L, L, L, L, L, L, P, P, P, P, C
};

int (isalnum)(int c) { return isalnum(c); }
int (isalpha)(int c) { return isalpha(c); }
int (iscntrl)(int c) { return iscntrl(c); }
int (isdigit)(int c) { return isdigit(c); }
int (isgraph)(int c) { return isgraph(c); }
int (islower)(int c) { return islower(c); }
int (isprint)(int c) { return isprint(c); }
int (ispunct)(int c) { return ispunct(c); }
int (isspace)(int c) { return isspace(c); }
int (isupper)(int c) { return isupper(c); }
int (isxdigit)(int c) { return isxdigit(c); }
int tolower(int c) { return isupper(c) ? c + 32 : c; }
int toupper(int c) { return islower(c) ? c - 32 : c; }
