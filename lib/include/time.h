/* Panos's clock: -1 if it isn't set, and no years after 1999 */
#ifndef _TIME_H
#define _TIME_H
#include <sys/types.h>
typedef long clock_t;
#define CLOCKS_PER_SEC 100
struct tm { int tm_sec, tm_min, tm_hour, tm_mday, tm_mon, tm_year, tm_wday, tm_yday, tm_isdst; };
time_t time(time_t *), mktime(struct tm *);
clock_t clock(void);
double difftime(time_t, time_t);
struct tm *gmtime(const time_t *), *localtime(const time_t *);
char *asctime(const struct tm *), *ctime(const time_t *);
size_t strftime(char *, size_t, const char *, const struct tm *);
#endif
