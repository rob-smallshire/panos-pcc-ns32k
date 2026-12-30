/* Streams, on the open, read, write, lseek and close of Acorn's C library */
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#undef main

#define READ 1
#define WRITE 2
#define LINE 4		/* write whenever a line ends */
#define MEMORY 8
#define USED 16
#define NONE 32		/* no buffer: write at once */
/* 64 and 128 are _EOF and _ERR */
#define CHOSEN 256	/* the program has said what it wants */
#define APPEND 512	/* every write goes to the end */

FILE _files[FOPEN_MAX] = {
	{ 0, 0, 0, 0, 0, 0, READ|USED, 0 },
	{ 0, 0, 0, 0, 0, 0, WRITE|USED, 1 },
	{ 0, 0, 0, 0, 0, 0, WRITE|USED|LINE, 2 },
};

int ansi_main(int, char **) _ACORN;	/* it may be compiled without -xkeepregs */
void acorn_exit(int) __asm__("_exit") _ACORN;		/* Acorn's, which knows nothing of these streams */

void (*_atexit)(void);	/* set by atexit, so that only programs which use that have it */

/* A command file goes on after a program unless its result is -64 or less (CLI$Stop), so 1 becomes -64 */
void exit(int status)
{
	FILE *f;

	if (_atexit)
		(*_atexit)();
	for (f = _files; f < _files + FOPEN_MAX; f++)
		if (f->_flag & USED)
			fclose(f);
	acorn_exit(status > 0 ? -63 - (status & 255) : status);
}

int main(int argc, char **argv)
{
	exit(ansi_main(argc, argv));
	return 0;
}

/* Between reading and writing neither count is set. This gets a stream into that state. */
static int settle(FILE *f)
{
	int n, position;

	if (f->_flag & MEMORY) {
		position = f->_ptr - f->_base;
		if (position > f->_end)
			f->_end = position;
	} else if (f->_rd > 0) {
		lseek(f->_file, (long)-f->_rd, SEEK_CUR);
		f->_ptr = f->_base;
	} else if (f->_ptr > f->_base && (f->_flag & WRITE) && f->_end) {
		n = f->_ptr - f->_base;
		f->_ptr = f->_base;
		if (write(f->_file, f->_base, n) != n)
			f->_flag |= _ERR;
	} else
		f->_ptr = f->_base;
	f->_rd = f->_wr = 0;
	if (!(f->_flag & MEMORY))
		f->_end = 0;		/* set while the buffer holds something to write */
	return f->_flag & _ERR ? EOF : 0;
}

static int getbuffer(FILE *f)
{
	if (f->_base == NULL) {
		if ((f->_base = malloc(BUFSIZ)) == NULL) {
			f->_flag |= _ERR;
			return 0;
		}
		f->_size = BUFSIZ;
		f->_ptr = f->_base;
		if (f == stdout && !(f->_flag & CHOSEN) && isatty(f->_file))
			f->_flag |= LINE;
	}
	return 1;
}

int _fill(FILE *f)
{
	int n;

	f->_rd = 0;
	if (!(f->_flag & READ) || !getbuffer(f))
		return EOF;
	if (f->_flag & MEMORY) {
		settle(f);
		n = f->_end - (f->_ptr - f->_base);
	} else {
		settle(f);
		if (f == stdin)
			fflush(stdout);
		n = read(f->_file, f->_base, f->_size);
	}
	if (n <= 0) {
		f->_flag |= n < 0 ? _ERR : _EOF;
		return EOF;
	}
	f->_rd = n - 1;
	return *f->_ptr++;
}

int _spill(int c, FILE *f)
{
	unsigned char *base;
	int used;

	f->_wr = 0;
	if (!(f->_flag & WRITE) || !getbuffer(f))
		return EOF;
	if (f->_flag & MEMORY) {
		f->_rd = 0;
		used = f->_ptr - f->_base;
		if (used >= f->_size) {
			if ((base = realloc(f->_base, f->_size + f->_size / 2)) == NULL) {
				f->_flag |= _ERR;
				return EOF;
			}
			f->_base = base;
			f->_ptr = base + used;
			f->_size += f->_size / 2;
		}
		f->_wr = f->_size - used;
	} else {
		if (f->_rd > 0 || f->_end == 0 || f->_ptr >= f->_base + f->_size)
			if (settle(f) != 0)
				return EOF;
		if (f->_end == 0 && (f->_flag & APPEND))
			lseek(f->_file, 0L, SEEK_END);
		f->_end = 1;
		if (!(f->_flag & (LINE|NONE)))
			f->_wr = f->_base + f->_size - f->_ptr;
	}
	*f->_ptr++ = (unsigned char)c;
	if (f->_wr > 0)
		f->_wr--;
	if (((f->_flag & NONE) || ((f->_flag & LINE) && c == '\n')) && settle(f) != 0)
		return EOF;
	return (unsigned char)c;
}

int fflush(FILE *f)
{
	int status = 0;

	if (f == NULL) {
		for (f = _files; f < _files + FOPEN_MAX; f++)
			if ((f->_flag & USED) && fflush(f) != 0)
				status = EOF;
		return status;
	}
	return f->_base ? settle(f) : 0;
}

int fclose(FILE *f)
{
	int status = fflush(f);

	if (!(f->_flag & MEMORY) && f->_file > 2 && close(f->_file) < 0)
		status = EOF;
	if (f->_base)
		free(f->_base);
	memset(f, 0, sizeof(FILE));
	return status;
}

/*
 * Panos copies the last part of a file's name to 15 characters on its stack without checking, so that from about 75 it
 * stops the program. No filing system allows a name nearly as long as this.
 */
int _toolong(const char *name)
{
	int n = 0;

	while (*name) {
		n = *name == '.' || *name == ':' ? 0 : n + 1;
		name++;
		if (n > 30) {
			errno = ENAMETOOLONG;
			return 1;
		}
	}
	return 0;
}

static FILE *openinto(FILE *f, const char *name, const char *mode)
{
	int update = mode[1] == '+' || (mode[1] && mode[2] == '+'), file;

	if (_toolong(name))
		return NULL;
	switch (mode[0]) {
	case 'r':
		file = open(name, update ? O_RDWR : O_RDONLY);
		break;
	case 'w':
		file = creat(name, 0666);
		if (file >= 0 && update) {
			close(file);
			file = open(name, O_RDWR);
		}
		break;
	case 'a':
		if ((file = open(name, O_RDWR)) < 0) {		/* O_WRONLY would empty it */
			if ((f = openinto(f, name, update ? "w+" : "w")) != NULL)
				f->_flag |= APPEND;
			return f;
		}
		lseek(file, 0L, SEEK_END);
		break;
	default:
		return NULL;
	}
	if (file < 0)
		return NULL;
	f->_flag = USED | (update ? READ|WRITE : mode[0] == 'r' ? READ : WRITE) | (mode[0] == 'a' ? APPEND : 0);
	f->_file = file;
	return f;
}

static FILE *unused(void)
{
	FILE *f;

	for (f = _files; f < _files + FOPEN_MAX; f++)
		if (!(f->_flag & USED))
			return f;
	return NULL;
}

FILE *fopen(const char *name, const char *mode)
{
	FILE *f = unused();

	return f ? openinto(f, name, mode) : NULL;
}

FILE *fdopen(int file, const char *mode)
{
	FILE *f = unused();

	if (f) {
		f->_flag = USED | (mode[1] == '+' || (mode[1] && mode[2] == '+') ? READ|WRITE : mode[0] == 'r' ? READ : WRITE) |
			(mode[0] == 'a' ? APPEND : 0);
		f->_file = file;
	}
	return f;
}

FILE *freopen(const char *name, const char *mode, FILE *f)
{
	fclose(f);
	return openinto(f, name, mode);
}

/* A temporary file is in memory, and goes when it is closed */
FILE *tmpfile(void)
{
	FILE *f = unused();

	if (f == NULL || (f->_base = malloc(BUFSIZ)) == NULL)
		return NULL;
	f->_ptr = f->_base;
	f->_size = BUFSIZ;
	f->_flag = USED|READ|WRITE|MEMORY;
	f->_file = -1;
	return f;
}

int fseek(FILE *f, long offset, int whence)
{
	unsigned char *base;

	settle(f);
	f->_flag &= ~_EOF;
	if (!(f->_flag & MEMORY))
		return lseek(f->_file, offset, whence) < 0 ? -1 : 0;
	if (whence == SEEK_CUR)
		offset += f->_ptr - f->_base;
	else if (whence == SEEK_END)
		offset += f->_end;
	if (offset < 0)
		return -1;
	if (offset > f->_end) {		/* leaves a hole, full of zeros */
		if (offset > f->_size) {
			if ((base = realloc(f->_base, offset + BUFSIZ)) == NULL)
				return -1;
			f->_base = base;
			f->_size = offset + BUFSIZ;
		}
		memset(f->_base + f->_end, 0, offset - f->_end);
	}
	f->_ptr = f->_base + offset;
	return 0;
}

long ftell(FILE *f)
{
	if (f->_flag & MEMORY)
		return f->_ptr - f->_base;
	settle(f);
	return lseek(f->_file, 0L, SEEK_CUR);
}

void rewind(FILE *f)
{
	fseek(f, 0L, SEEK_SET);
	f->_flag &= ~_ERR;
}

int ungetc(int c, FILE *f)
{
	if (c == EOF || !(f->_flag & READ) || f->_ptr <= f->_base)
		return EOF;
	if (f->_rd < 0)
		f->_rd = 0;
	f->_rd++;
	*--f->_ptr = (unsigned char)c;
	f->_flag &= ~_EOF;
	return c;
}

/* Whether a large piece can go straight between a file and the program, which takes little more than half the time of 1 KB after another */
static int direct(FILE *f, int way)
{
	return !(f->_flag & MEMORY) && (f->_flag & way) && f != stdin && f != stdout && settle(f) == 0;
}

size_t fread(void *to, size_t size, size_t n, FILE *f)
{
	unsigned char *t = to;
	size_t left = size * n, some;
	int c;

	while (left > 0) {
		if (f->_rd <= 0 && left >= BUFSIZ && direct(f, READ)) {
			if ((c = read(f->_file, t, left)) <= 0) {
				f->_flag |= c < 0 ? _ERR : _EOF;
				break;
			}
			t += c;
			left -= c;
		} else if (f->_rd > 0) {
			some = (size_t)f->_rd < left ? (size_t)f->_rd : left;
			memcpy(t, f->_ptr, some);
			t += some;
			f->_ptr += some;
			f->_rd -= some;
			left -= some;
		} else {
			if ((c = _fill(f)) == EOF)
				break;
			*t++ = (unsigned char)c;
			left--;
		}
	}
	return size ? (size * n - left) / size : 0;
}

size_t fwrite(const void *from, size_t size, size_t n, FILE *f)
{
	const unsigned char *p = from;
	size_t left = size * n, some;

	while (left > 0) {
		if (f->_wr <= 0 && left >= BUFSIZ && !(f->_flag & (LINE|NONE|APPEND)) && direct(f, WRITE)) {
			if (write(f->_file, p, left) != (int)left) {
				f->_flag |= _ERR;
				break;
			}
			left = 0;
		} else if (f->_wr > 0) {
			some = (size_t)f->_wr < left ? (size_t)f->_wr : left;
			memcpy(f->_ptr, p, some);
			p += some;
			f->_ptr += some;
			f->_wr -= some;
			left -= some;
		} else {
			if (_spill(*p, f) == EOF)
				break;
			p++;
			left--;
		}
	}
	return size ? (size * n - left) / size : 0;
}

char *fgets(char *line, int size, FILE *f)
{
	char *p = line;
	int c = EOF;

	while (--size > 0 && (c = getc(f)) != EOF)
		if ((*p++ = (char)c) == '\n')
			break;
	if (c == EOF && p == line)
		return NULL;
	*p = 0;
	return line;
}

int fputs(const char *s, FILE *f)
{
	size_t n = strlen(s);

	return fwrite(s, 1, n, f) == n ? 0 : EOF;
}

int puts(const char *s)
{
	return fputs(s, stdout) == EOF || putc('\n', stdout) == EOF ? EOF : 0;
}

int getw(FILE *f)
{
	int w;

	return fread(&w, sizeof(w), 1, f) == 1 ? w : EOF;
}

int putw(int w, FILE *f)
{
	return fwrite(&w, sizeof(w), 1, f) == 1 ? 0 : EOF;
}

int fgetc(FILE *f) { return getc(f); }
int fputc(int c, FILE *f) { return putc(c, f); }
int getchar(void) { return getc(stdin); }
int putchar(int c) { return putc(c, stdout); }
void clearerr(FILE *f) { f->_flag &= ~(_EOF|_ERR); }

/* The buffer is always our own, of our own size */
int setvbuf(FILE *f, char *buffer, int mode, size_t size)
{
	settle(f);
	f->_flag = (f->_flag & ~(LINE|NONE)) | CHOSEN | (mode == _IOLBF ? LINE : mode == _IONBF ? NONE : 0);
	return 0;
}

void setbuf(FILE *f, char *buffer)
{
	setvbuf(f, buffer, buffer ? _IOFBF : _IONBF, BUFSIZ);
}

void perror(const char *text)
{
	fprintf(stderr, "%s: %s\n", text, strerror(errno));
}
