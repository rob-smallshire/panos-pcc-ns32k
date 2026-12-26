/* Input and output. This replaces the stream functions of Acorn's C library, using only its open, read,
 * write, lseek and close. Panos's linker rejects a second definition of a name that a library has, so
 * these have other names. A program must be compiled with -Dmain=ansi_main, for its files to be flushed. */
#ifndef _STDIO_H
#define _STDIO_H
#include <stddef.h>
#include <stdarg.h>
#include <sys/types.h>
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
#define fclose ansi_fclose
#define fflush ansi_fflush
#define fgetc ansi_fgetc
#define fputc ansi_fputc
#define fputs ansi_fputs
#define fgets ansi_fgets
#define fopen ansi_fopen
#define fdopen ansi_fdopen
#define gets ansi_gets
#define freopen ansi_freopen
#define fread ansi_fread
#define fwrite ansi_fwrite
#define fseek ansi_fseek
#define ftell ansi_ftell
#define rewind ansi_rewind
#define setbuf ansi_setbuf
#define perror ansi_perror
#define getchar ansi_getchar
#define putchar ansi_putchar
#define puts ansi_puts
#define ungetc ansi_ungetc
#define getw ansi_getw
#define putw ansi_putw
#define printf ansi_printf
#define fprintf ansi_fprintf
#define sprintf ansi_sprintf
#define scanf ansi_scanf
#define fscanf ansi_fscanf
#define sscanf ansi_sscanf
#define clearerr ansi_clearerr
int _fill(FILE *), _spill(int, FILE *);
#define getc(f) (--(f)->_rd >= 0 ? *(f)->_ptr++ : _fill(f))
#define putc(c, f) (--(f)->_wr >= 0 ? (*(f)->_ptr++ = (unsigned char)(c)) : _spill((c), (f)))
#define _EOF 64
#define _ERR 128
#define feof(f) (((f)->_flag & _EOF) != 0)
#define ferror(f) (((f)->_flag & _ERR) != 0)
#define fileno(f) ((f)->_file)
void clearerr(FILE *);
int fclose(FILE *), fflush(FILE *), fgetc(FILE *), fputc(int, FILE *), fputs(const char *, FILE *);
char *fgets(char *, int, FILE *);
FILE *fopen(const char *, const char *), *fdopen(int, const char *), *freopen(const char *, const char *, FILE *), *tmpfile(void);
size_t fread(void *, size_t, size_t, FILE *), fwrite(const void *, size_t, size_t, FILE *);
int fseek(FILE *, long, int);
long ftell(FILE *);
void perror(const char *), rewind(FILE *), setbuf(FILE *, char *);
int getchar(void), putchar(int), puts(const char *), ungetc(int, FILE *), getw(FILE *), putw(int, FILE *);
int printf(const char *, ...), fprintf(FILE *, const char *, ...), sprintf(char *, const char *, ...);
int vprintf(const char *, va_list), vfprintf(FILE *, const char *, va_list), vsprintf(char *, const char *, va_list);
int snprintf(char *, size_t, const char *, ...), vsnprintf(char *, size_t, const char *, va_list);
int scanf(const char *, ...), fscanf(FILE *, const char *, ...), sscanf(const char *, const char *, ...);
int vscanf(const char *, va_list), vfscanf(FILE *, const char *, va_list), vsscanf(const char *, const char *, va_list);
int setvbuf(FILE *, char *, int, size_t), fgetpos(FILE *, fpos_t *), fsetpos(FILE *, const fpos_t *);
int remove(const char *), rename(const char *, const char *);
char *gets(char *), *tmpnam(char *);
#endif
