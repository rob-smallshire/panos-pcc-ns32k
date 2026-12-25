/* Only enough to ask whether a name is a directory: see stat() in system.c */
#ifndef _SYS_STAT_H
#define _SYS_STAT_H
#include <sys/types.h>
struct stat { int st_mode; dev_t st_dev; ino_t st_ino; };
#define S_IFMT 0170000
#define S_IFDIR 0040000
#define S_ISDIR(mode) (((mode) & S_IFMT) == S_IFDIR)
int stat(const char *, struct stat *);
#endif
