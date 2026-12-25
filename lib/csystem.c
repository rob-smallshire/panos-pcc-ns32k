/* What Acorn's C library lacks for dealing with the system */
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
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

/* Only reading can be asked about */
int access(const char *name, int mode)
{
	int file = open(name, O_RDONLY);

	if (file < 0)
		return -1;
	close(file);
	return 0;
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
