#ifndef _UNISTD_H
#define _UNISTD_H
#include <sys/types.h>
#define STDIN_FILENO 0
#define STDOUT_FILENO 1
#define STDERR_FILENO 2
#define R_OK 4
int access(const char *, int);
int close(int), isatty(int), read(int, void *, unsigned), unlink(const char *), write(int, const void *, unsigned);
long lseek(int, long, int);
int getopt(int, char * const [], const char *);
extern char *optarg;
extern int optind, opterr, optopt;
void _exit(int);
#endif
