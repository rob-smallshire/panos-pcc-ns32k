#ifndef _FCNTL_H
#define _FCNTL_H
#define O_RDONLY 0
#define O_WRONLY 1
#define O_RDWR 2
#define O_CREAT 0100
#define O_EXCL 0200
/* A function of Acorn's library, which may change every register */
#ifndef _ACORN
#define _ACORN __attribute__((no_callee_saved_registers))
#endif
int open(const char *, int, ...) _ACORN, creat(const char *, int) _ACORN;
#endif
