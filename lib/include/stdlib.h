#ifndef _STDLIB_H
#define _STDLIB_H
#include <stddef.h>
/* PCC's functions that replace Acorn's have other names for the linker, which refuses a name that is both in a program
 * and in a library. For C they are ordinary names, so that a member or a variable may be called the same. */
#ifndef _RENAMED
#define _RENAMED(name) __asm__("_ansi_" name)
#endif
#define EXIT_SUCCESS 0
#define EXIT_FAILURE 1
#define RAND_MAX 32767
typedef struct { int quot, rem; } div_t;
typedef struct { long quot, rem; } ldiv_t;
int abs(int);
long labs(long);
long long llabs(long long);
div_t div(int, int);
ldiv_t ldiv(long, long);
int atexit(void (*)(void));
extern void (*_atexit)(void);
int atoi(const char *);
long atol(const char *);
double atof(const char *), strtod(const char *, char **);
#define strtold strtod
void abort(void);
void *bsearch(const void *, const void *, size_t, size_t, int (*)(const void *, const void *));
void *calloc(size_t, size_t);
void exit(int) _RENAMED("exit");
/* Acorn's own free and realloc damage the heap when they are given NULL */
void free(void *) _RENAMED("free");
char *getenv(const char *);
void *malloc(size_t);
void qsort(void *, size_t, size_t, int (*)(const void *, const void *));
/* Acorn's own rand gives less than 16384, and ANSI C promises more */
int rand(void) _RENAMED("rand");
void *realloc(void *, size_t) _RENAMED("realloc");
void srand(unsigned int) _RENAMED("srand");
long strtol(const char *, char **, int);
unsigned long strtoul(const char *, char **, int);
long long strtoll(const char *, char **, int);
unsigned long long strtoull(const char *, char **, int);
int system(const char *);
#endif
