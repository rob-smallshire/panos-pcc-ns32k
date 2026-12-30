#ifndef _CTYPE_H
#define _CTYPE_H
int isalnum(int), isalpha(int), iscntrl(int), isdigit(int), isgraph(int), islower(int);
int isprint(int), ispunct(int), isspace(int), isupper(int), isxdigit(int);
/* PCC's functions that replace Acorn's have other names for the linker: see stdlib.h */
int tolower(int) __asm__("_ansi_tolower"), toupper(int) __asm__("_ansi_toupper");

/* The kinds of the characters from EOF, which is -1, to 255 */
extern const unsigned char _ctype[];
#define isalnum(c) (_ctype[(c) + 1] & 7)
#define isalpha(c) (_ctype[(c) + 1] & 3)
#define iscntrl(c) (_ctype[(c) + 1] & 32)
#define isdigit(c) (_ctype[(c) + 1] & 4)
#define isgraph(c) (_ctype[(c) + 1] & 23)
#define islower(c) (_ctype[(c) + 1] & 2)
#define isprint(c) (_ctype[(c) + 1] & 151)
#define ispunct(c) (_ctype[(c) + 1] & 16)
#define isspace(c) (_ctype[(c) + 1] & 8)
#define isupper(c) (_ctype[(c) + 1] & 1)
#define isxdigit(c) (_ctype[(c) + 1] & 68)
#endif
