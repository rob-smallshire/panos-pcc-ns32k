#ifndef _SYS_STAT_H
#define _SYS_STAT_H
#include <sys/types.h>
/* st_mode has only the type and the usual permissions, st_ino is never the same twice, and st_mtime is 0 if there is no date */
struct stat { int st_mode; dev_t st_dev; ino_t st_ino; off_t st_size; time_t st_mtime; };
#define S_IFMT 0170000
#define S_IFDIR 0040000
#define S_IFREG 0100000
#define S_ISDIR(mode) (((mode) & S_IFMT) == S_IFDIR)
#define S_ISREG(mode) (((mode) & S_IFMT) == S_IFREG)
int stat(const char *, struct stat *);
int mkdir(const char *, mode_t);
#endif
