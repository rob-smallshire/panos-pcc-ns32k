/*
 * The start of each of PCC's programs, and the assembler, on Panos. They are compiled with main, fopen,
 * freopen and access renamed to the pcc_ functions here (pccnames.h).
 *
 * Panos looks for options of its own in a program's arguments, even inside a word: the -i of hello-i chooses
 * the input stream. Quotes prevent that, but also stop a command file from putting its arguments in. So:
 *
 *	+xuchar		is -xuchar
 *	+DA=1,B		is -DA=1 -DB, and the same for I, S and U; +D alone is nothing
 *	+xansi		is nothing: pcc-cmd gives +x<Float>, which is +xansi or +xieee
 *	+xacornregs	is nothing, too: +x<Registers>regs is that or +xkeepregs
 *	hello.c		is hello-c
 *
 * An included file "sys/stat.h" is sys.stat-h.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#undef main

#define MAXARGS 100
#define MAXNAME 256

int pcc_main(int, char **);

/* The Panos name of a file, in place: it never gets longer */
static char *panosname(char *name)
{
	static const char *const types[] = { "c", "h", "i", "m", "s", "aof" };
	char *from = name, *to = name, *type;
	int i, slash = strchr(name, '/') != NULL;

	while (*from) {
		if (slash && (from == name || from[-1] == '/')) {
			if (from[0] == '.' && from[1] == '/') {
				from += 2;
				continue;
			}
			if (from[0] == '.' && from[1] == '.' && from[2] == '/') {
				*to++ = '^';
				from += 2;
				continue;
			}
		}
		*to++ = *from == '/' ? '.' : *from;
		from++;
	}
	*to = 0;
	if ((type = strrchr(name, '.')) != NULL && type > name)
		for (i = 0; i < sizeof types / sizeof types[0]; i++)
			if (strcmp(type + 1, types[i]) == 0)
				*type = '-';
	return name;
}

static char *copyname(char *buffer, const char *name)
{
	if (strlen(name) >= MAXNAME)
		return NULL;
	return panosname(strcpy(buffer, name));
}

FILE *pcc_fopen(const char *name, const char *mode)
{
	char buffer[MAXNAME];

	return copyname(buffer, name) ? fopen(buffer, mode) : NULL;
}

FILE *pcc_freopen(const char *name, const char *mode, FILE *f)
{
	char buffer[MAXNAME];

	return copyname(buffer, name) ? freopen(buffer, mode, f) : NULL;
}

int pcc_access(const char *name, int mode)
{
	char buffer[MAXNAME];

	return copyname(buffer, name) ? access(buffer, mode) : -1;
}

static char *args[MAXARGS + 1];
static int nargs;

static void addarg(char *text)
{
	if (nargs == MAXARGS) {
		fprintf(stderr, "too many arguments\n");
		exit(1);
	}
	args[nargs++] = text;
}

int ansi_main(int argc, char **argv)
{
	char *arg, *item, *next, *option;
	int i;

	_panosreserve = 0;	/* the larger sources need all the memory there is */
	for (i = 0; i < argc; i++) {
		arg = argv[i];
		if (strcmp(arg, "+xansi") == 0 || strcmp(arg, "+xacornregs") == 0)
			continue;
		if (i == 0 || arg[0] == '-' || arg[0] == 0)
			addarg(arg);
		else if (arg[0] != '+')
			addarg(panosname(arg));
		else if (arg[1] == 0 || strchr("DISU", arg[1]) == NULL) {
			arg[0] = '-';
			addarg(arg);
		} else
			for (item = arg + 2; item; item = next) {
				if ((next = strchr(item, ',')) != NULL)
					*next++ = 0;
				if (*item == 0)
					continue;
				if ((option = malloc(strlen(item) + 3)) == NULL) {
					fprintf(stderr, "out of memory\n");
					exit(1);
				}
				sprintf(option, "-%c%s", arg[1], item);
				addarg(option);
			}
	}
	args[nargs] = NULL;
	return pcc_main(nargs, args);
}
