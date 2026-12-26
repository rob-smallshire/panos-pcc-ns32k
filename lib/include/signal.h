/* Panos has events instead, which the library does not map to signals */
#ifndef _SIGNAL_H
#define _SIGNAL_H
#define SIGINT 2
#define SIGILL 4
#define SIGABRT 6
#define SIGFPE 8
#define SIGSEGV 11
#define SIGTERM 15
#define SIG_DFL ((void (*)(int))0)
#define SIG_IGN ((void (*)(int))1)
#define SIG_ERR ((void (*)(int))-1)
typedef int sig_atomic_t;
int raise(int);
typedef void (*sighandler_t)(int);
#define signal(number, handler) ((void)(handler), SIG_DFL)
#endif
