/* Panos has events instead, which the library does not map to signals */
#ifndef _SIGNAL_H
#define _SIGNAL_H
#define SIGSEGV 11
#define SIG_DFL ((void (*)(int))0)
typedef void (*sighandler_t)(int);
#define signal(number, handler) ((void)(handler), SIG_DFL)
#endif
