/* Included before each of the sources of PCC and panasm, so that they open files through pccmain.c, which changes names
 * like hello.c to Panos's hello-c. */
#include <stdio.h>
#include <unistd.h>

FILE *pcc_fopen(const char *, const char *), *pcc_freopen(const char *, const char *, FILE *);
int pcc_access(const char *, int);
#define fopen pcc_fopen
#define freopen pcc_freopen
#define access pcc_access
