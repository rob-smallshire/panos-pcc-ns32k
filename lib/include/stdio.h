/* Input and output. This replaces the stream functions of Acorn's C library, using only its open, read,
 * write, lseek and close. Panos's linker rejects a second definition of a name that a library has, so
 * these have other names. A program must be compiled with -Dmain=ansi_main, for its files to be flushed. */
#ifndef _STDIO_H
#define _STDIO_H
#include <stddef.h>
#include <stdarg.h>
#include <sys/types.h>
/* PCC's functions that replace Acorn's have other names for the linker, which refuses a name that is both in a program
 * and in a library. For C they are ordinary names, so that a member or a variable may be called the same. */
#ifndef _RENAMED
#define _RENAMED(name) __asm__("_ansi_" name)
#endif
typedef struct {
	unsigned char *_ptr;	/* the next byte */
	int _rd;		/* bytes left to read */
	int _wr;		/* space left to write in */
	unsigned char *_base;	/* the buffer, or all of a file in memory */
	int _size;		/* of that */
	int _end;		/* length of a file in memory */
	int _flag;
	int _file;
} FILE;
extern FILE _files[];
#define stdin (&_files[0])
#define stdout (&_files[1])
#define stderr (&_files[2])
#define EOF (-1)
#define BUFSIZ 1024
#define FOPEN_MAX 20
#define FILENAME_MAX 256
#define L_tmpnam 20
#define TMP_MAX 10000
#define _IOFBF 0
#define _IOLBF 1
#define _IONBF 2
typedef long fpos_t;
#define SEEK_SET 0
#define SEEK_CUR 1
#define SEEK_END 2
int _fill(FILE *), _spill(int, FILE *);
#define getc(f) (--(f)->_rd >= 0 ? *(f)->_ptr++ : _fill(f))
#define putc(c, f) (--(f)->_wr >= 0 ? (*(f)->_ptr++ = (unsigned char)(c)) : _spill((c), (f)))
#define _EOF 64
#define _ERR 128
#define feof(f) (((f)->_flag & _EOF) != 0)
#define ferror(f) (((f)->_flag & _ERR) != 0)
#define fileno(f) ((f)->_file)
void clearerr(FILE *) _RENAMED("clearerr");
int fclose(FILE *) _RENAMED("fclose"), fflush(FILE *) _RENAMED("fflush"), fgetc(FILE *) _RENAMED("fgetc");
int fputc(int, FILE *) _RENAMED("fputc"), fputs(const char *, FILE *) _RENAMED("fputs");
char *fgets(char *, int, FILE *) _RENAMED("fgets");
FILE *fopen(const char *, const char *) _RENAMED("fopen"), *fdopen(int, const char *) _RENAMED("fdopen");
FILE *freopen(const char *, const char *, FILE *) _RENAMED("freopen"), *tmpfile(void);
size_t fread(void *, size_t, size_t, FILE *) _RENAMED("fread");
size_t fwrite(const void *, size_t, size_t, FILE *) _RENAMED("fwrite");
int fseek(FILE *, long, int) _RENAMED("fseek");
long ftell(FILE *) _RENAMED("ftell");
void perror(const char *) _RENAMED("perror"), rewind(FILE *) _RENAMED("rewind");
void setbuf(FILE *, char *) _RENAMED("setbuf");
int getchar(void) _RENAMED("getchar"), putchar(int) _RENAMED("putchar"), puts(const char *) _RENAMED("puts");
int ungetc(int, FILE *) _RENAMED("ungetc"), getw(FILE *) _RENAMED("getw"), putw(int, FILE *) _RENAMED("putw");
int printf(const char *, ...) _RENAMED("printf"), fprintf(FILE *, const char *, ...) _RENAMED("fprintf");
int sprintf(char *, const char *, ...) _RENAMED("sprintf");
int vprintf(const char *, va_list), vfprintf(FILE *, const char *, va_list), vsprintf(char *, const char *, va_list);
int snprintf(char *, size_t, const char *, ...), vsnprintf(char *, size_t, const char *, va_list);
int scanf(const char *, ...) _RENAMED("scanf"), fscanf(FILE *, const char *, ...) _RENAMED("fscanf");
int sscanf(const char *, const char *, ...) _RENAMED("sscanf");
int vscanf(const char *, va_list), vfscanf(FILE *, const char *, va_list), vsscanf(const char *, const char *, va_list);
int setvbuf(FILE *, char *, int, size_t), fgetpos(FILE *, fpos_t *), fsetpos(FILE *, const fpos_t *);
int remove(const char *), rename(const char *, const char *);
char *gets(char *) _RENAMED("gets"), *tmpnam(char *);
#endif
