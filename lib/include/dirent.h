/* Directories, with the names that programs open: tracker-py, though ADFS has it as tracker in _py. There is no . or .. */
#ifndef _DIRENT_H
#define _DIRENT_H
#include <sys/types.h>
#define DT_UNKNOWN 0
#define DT_DIR 4
#define DT_REG 8
struct dirent { ino_t d_ino; unsigned char d_type; char d_name[43]; };
typedef struct _DIR DIR;
DIR *opendir(const char *);
struct dirent *readdir(DIR *);
void rewinddir(DIR *);
int closedir(DIR *);
#endif
