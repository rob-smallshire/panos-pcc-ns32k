#ifndef _CTYPE_H
#define _CTYPE_H
/* A function of Acorn's library, which may change every register */
#ifndef _ACORN
#define _ACORN __attribute__((no_callee_saved_registers))
#endif
int isalnum(int), isalpha(int), iscntrl(int), isdigit(int), isgraph(int), islower(int);
int isprint(int), ispunct(int), isspace(int), isupper(int), isxdigit(int);
int tolower(int) _ACORN, toupper(int) _ACORN;
#endif
