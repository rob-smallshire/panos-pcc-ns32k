#ifndef _STDLIB_H
#define _STDLIB_H
#include <stddef.h>
/* PCC's functions that replace Acorn's have other names for the linker, which refuses a name that is both in a program
 * and in a library. For C they are ordinary names, so that a member or a variable may be called the same. */
#ifndef _RENAMED
#define _RENAMED(name) __asm__("_ansi_" name)
#endif
/* A function of Acorn's library, which may change every register */
#ifndef _ACORN
#define _ACORN __attribute__((no_callee_saved_registers))
#endif
#define EXIT_SUCCESS 0
#define EXIT_FAILURE 1
#define RAND_MAX 32767
typedef struct { int quot, rem; } div_t;
typedef struct { long quot, rem; } ldiv_t;
int abs(int) _ACORN;
long labs(long);
long long llabs(long long);
div_t div(int, int);
ldiv_t ldiv(long, long);
int atexit(void (*)(void));
extern void (*_atexit)(void);
int atoi(const char *) _ACORN;
long atol(const char *) _ACORN;
double atof(const char *) _ACORN, strtod(const char *, char **);
#define strtold strtod
void abort(void);
void *bsearch(const void *, const void *, size_t, size_t, int (*)(const void *, const void *));
/* Acorn's own calloc is slow */
void *calloc(size_t, size_t) _RENAMED("calloc");
void exit(int) _RENAMED("exit");
/* Acorn's own free and realloc damage the heap when they are given NULL */
void free(void *) _RENAMED("free");
char *getenv(const char *) _ACORN;
void *malloc(size_t) _ACORN;
/* What malloc leaves to Panos, which can be changed at any time, and the largest block that it could get from Panos now */
extern long _panosreserve;
long _panosfree(void);
void qsort(void *, size_t, size_t, int (*)(const void *, const void *));
/* Acorn's own rand gives less than 16384, and ANSI C promises more */
int rand(void) _RENAMED("rand");
void *realloc(void *, size_t) _RENAMED("realloc");
void srand(unsigned int) _RENAMED("srand");
long strtol(const char *, char **, int);
unsigned long strtoul(const char *, char **, int);
long long strtoll(const char *, char **, int);
unsigned long long strtoull(const char *, char **, int);
int system(const char *) _ACORN;
#endif
