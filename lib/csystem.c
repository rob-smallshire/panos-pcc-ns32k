/* What Acorn's C library lacks for dealing with the system */
#include <errno.h>
#include <panos.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#define EPOCH 2208988800u	/* seconds from 1900 to 1970 */

int _toolong(const char *);	/* in cstdio.c, sets errno */

/*
 * Sets errno for an error of Panos's, and returns -1. The low half is the module that found it, FE for File and CE for the BBC
 * Micro, and the error there. The rest differs each time.
 */
int _panoserror(int error)
{
	switch (error & 0xFFFF) {
	case 0xFE03: case 0xFE09: case 0xFE1C: case 0xCED6:
		errno = ENOENT;
		break;
	case 0xFE0E: case 0xFE14: case 0xCEC4:
		errno = EEXIST;
		break;
	case 0xFE1D: case 0xCEB4:
		errno = ENOTEMPTY;
		break;
	case 0xFE19: case 0xFE1A: case 0xFE1B: case 0xCEBD: case 0xCEC3: case 0xCEC9:
		errno = EACCES;
		break;
	case 0xFE0B: case 0xFE0C: case 0xFE13: case 0xFE1E: case 0xCECC:	/* not a name that this device could have */
		errno = EINVAL;
		break;
	case 0xFE15:
		errno = ENOTDIR;
		break;
	case 0xFE1F:		/* a directory on a DFS floppy, for one */
		errno = EPERM;
		break;
	case 0xFE16: case 0xFE26: case 0xCEC2:	/* open, or the current directory or one that it is in */
		errno = EBUSY;
		break;
	case 0xCEB3: case 0xCEC6:
		errno = ENOSPC;
		break;
	default:
		errno = EIO;
	}
	return -1;
}

/* . and .. are @ and ^ to Panos */
const char *_dirname(const char *name)
{
	if (name[0] == '.' && name[1] == 0)
		return "@";
	return strcmp(name, "..") == 0 ? "^" : name;
}

int stat(const char *name, struct stat *st)
{
	static int number;
	struct FileData data;
	struct BTim date;
	int kind;

	name = _dirname(name);
	if (_toolong(name))
		return -1;
	kind = GetFileInformation(&data, &date, name, strlen(name));
	if (kind < 0)
		return _panoserror(kind);
	st->st_mode = kind == 2 ? S_IFDIR | 0755 : S_IFREG | 0644;
	st->st_dev = 0;
	st->st_ino = ++number;		/* so that no two names look like the same file */
	st->st_size = data.Length;
	st->st_mtime = date.High == 0 && date.Low == 0 ? 0 : (time_t)((unsigned int)(*(unsigned long long *)&date / 100) - EPOCH);
	return 0;
}

/* Only reading can be asked about. This is less work for Panos than opening the file. */
int access(const char *name, int mode)
{
	struct FileData information;
	struct BTim date;
	size_t length = strlen(name);

	if (length && name[length - 1] == ':')
		return 0;		/* a device */
	return GetFileInformation(&information, &date, name, length) < 0 ? -1 : 0;
}

void abort(void)
{
	fputs("abort\n", stderr);
	exit(1);
}

void _assertfail(const char *text, const char *filename, int line)
{
	fprintf(stderr, "%s, line %d: assertion failed: %s\n", filename, line, text);
	exit(1);
}
