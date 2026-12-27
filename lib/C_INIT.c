/*
 * The start of a C program on Panos: its arguments and its three streams. A module of exactly this name takes the place
 * of C_INIT in Acorn's library, which is wrong about Panos's Name: the length of the program's name is its result,
 * and it never sets its third argument. So Acorn's module puts a zero at buffer[length] with whatever length was on
 * the stack. In a command file that has a .key line that can be some 65,000: beyond 1 MB, which is the start of
 * memory again, and so in Panos's own code. The next open then fails, or stops the machine.
 *
 * This one also allows more and longer arguments: 100 rather than 32, and 1000 characters rather than 255.
 */
#include <stdlib.h>
#include <string.h>

#define PANOS __attribute__((stdcall))
#define LINE 1000

int Name(char *buffer, int size, int *length) PANOS;
int ArgumentInit(int *handle, const char *key, int length, int, int, const char *, int, void (*)(void)) PANOS;
int GetNumberOfValues(int *number, const char *keyword, int length, int handle) PANOS;
int GetStringArg(char *buffer, int size, int *length, const char *keyword, int klength, int n, int handle) PANOS;
int DecodeEnd(int handle) PANOS;
void acorn_exit(int) __asm__("_exit") _ACORN;		/* Acorn's: no stream is open yet */
void _initio(const char *, const char *, const char *);

int _ieee;		/* the program was compiled with --ieee: set by cieeemn.c */
int _argc;
char *_argv[100];

static void nothing(void)
{
}

static void check(int result)
{
	if (result < 0)
		acorn_exit(result);
}

/* A copy of a string that Panos gave */
static char *copy(char *buffer, int length)
{
	char *text;

	if (length < 0 || length > LINE)
		length = 0;
	buffer[length] = 0;
	if ((text = malloc(length + 1)) != NULL)
		strcpy(text, buffer);
	return text;
}

void _init(void)
{
	char buffer[LINE + 1], *p;
	int length, handle, number, i;

	check(length = Name(buffer, LINE, &number));
	_argv[0] = copy(buffer, length);
	_argc = 1;
	check(ArgumentInit(&handle, "ARGS/L", 6, -1, -1, "", 0, nothing));
	check(GetNumberOfValues(&number, "ARGS", 4, handle));
	for (i = 1; i <= number; i++) {
		length = 0;
		check(GetStringArg(buffer, LINE, &length, "ARGS", 4, i, handle));
		if ((p = copy(buffer, length)) == NULL)
			break;
		for (;;) {
			while (*p && *p <= ' ')
				p++;
			if (*p == 0 || _argc == sizeof _argv / sizeof _argv[0] - 1)
				break;
			_argv[_argc++] = p;
			while (*p > ' ')
				p++;
			if (*p)
				*p++ = 0;
		}
	}
	check(DecodeEnd(handle));
	_initio("Input:", "Output:", "Error:");
}
