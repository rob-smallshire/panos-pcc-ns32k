#ifndef _UNISTD_H
#define _UNISTD_H
#include <sys/types.h>
/* A function of Acorn's library, which may change every register */
#ifndef _ACORN
#define _ACORN __attribute__((no_callee_saved_registers))
#endif
#define STDIN_FILENO 0
#define STDOUT_FILENO 1
#define STDERR_FILENO 2
#define R_OK 4
int access(const char *, int);
int close(int) _ACORN, isatty(int) _ACORN, read(int, void *, unsigned) _ACORN, unlink(const char *);
int write(int, const void *, unsigned) _ACORN;
long lseek(int, long, int) _ACORN;
char *getcwd(char *, size_t);
int chdir(const char *), rmdir(const char *);
int getopt(int, char * const [], const char *) _ACORN;
extern char *optarg;
extern int optind, opterr, optopt;
void _exit(int) _ACORN;
#endif
