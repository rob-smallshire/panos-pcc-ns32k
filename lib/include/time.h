#ifndef _TIME_H
#define _TIME_H
#include <sys/types.h>
time_t time(time_t *);
char *ctime(const time_t *);
#endif
