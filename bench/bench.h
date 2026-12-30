/*
 * For the benchmarks, in the C that Acorn's compiler takes as well as PCC. A program calls REPORT with a name, how often it did the
 * work, and a number that shows that it did it right.
 */
#include <stdio.h>
#ifdef __PCC__		/* its headers tell which functions are Acorn's, and may change every register */
#include <math.h>
#include <stdlib.h>
#include <string.h>
#endif
#ifdef ACORN		/* with Acorn's stdio.h, which declares no functions */
extern FILE *fopen() _ACORN;
extern char *fgets() _ACORN;
extern int fclose() _ACORN, fputs() _ACORN, fwrite() _ACORN, fread() _ACORN, _filbuf() _ACORN, _flsbuf() _ACORN;
extern int printf() _ACORN, fprintf() _ACORN, sprintf() _ACORN, sscanf() _ACORN;
#endif
extern long ticks();
static long bench_start;
#define START bench_start = ticks();
#define REPORT(name, times, check) { long t = ticks() - bench_start; printf("@ %s %ld %ld %ld\n", name, t, (long)(times), (long)(check)); }
