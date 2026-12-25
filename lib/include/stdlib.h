#ifndef _STDLIB_H
#define _STDLIB_H
#include <stddef.h>
#define EXIT_SUCCESS 0
#define EXIT_FAILURE 1
int abs(int);
int atoi(const char *);
long atol(const char *);
double atof(const char *), strtod(const char *, char **);
#define strtold strtod
void abort(void);
void *bsearch(const void *, const void *, size_t, size_t, int (*)(const void *, const void *));
void *calloc(size_t, size_t);
#define exit ansi_exit
void exit(int);
/* Acorn's own free and realloc damage the heap when they are given NULL */
#define free ansi_free
#define realloc ansi_realloc
void free(void *);
char *getenv(const char *);
void *malloc(size_t);
void qsort(void *, size_t, size_t, int (*)(const void *, const void *));
int rand(void);
void *realloc(void *, size_t);
void srand(unsigned int);
long strtol(const char *, char **, int);
unsigned long strtoul(const char *, char **, int);
long long strtoll(const char *, char **, int);
unsigned long long strtoull(const char *, char **, int);
int system(const char *);
#endif
