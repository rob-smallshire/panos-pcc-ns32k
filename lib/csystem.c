/* What Acorn's C library lacks for dealing with the system */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

/* Panos has no such call that is cheap. Opening a file in the directory will tell. */
int stat(const char *name, struct stat *st)
{
	static int number;

	st->st_mode = S_IFDIR;
	st->st_dev = 0;
	st->st_ino = ++number;		/* so that no two names look like the same file */
	return 0;
}

/* Panos's own procedures remove their arguments, and return a negative number for an error */
int GetFileInformation(int *information, int *date, const char *name, size_t length) __attribute__((stdcall));

/* Only reading can be asked about. This is less work for Panos than opening the file. */
int access(const char *name, int mode)
{
	int information[4], date[2];
	size_t length = strlen(name);

	if (length && name[length - 1] == ':')
		return 0;		/* a device */
	return GetFileInformation(information, date, name, length) < 0 ? -1 : 0;
}

/* The clock is not read yet */
time_t time(time_t *where)
{
	if (where)
		*where = 0;
	return 0;
}

char *ctime(const time_t *when)
{
	return "Thu Jan  1 00:00:00 1970\n";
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
