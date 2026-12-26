/*
 * The C features and the library functions that programs being ported want. All it prints is the same on any computer,
 * so ansi.expected is what it printed on a modern one:
 *   cc -w -funsigned-char -DHOST tests/panos/ansi.c && TZ=UTC ./a.out abc
 */
#include <errno.h>
#include <float.h>
#include <inttypes.h>
#include <limits.h>
#include <locale.h>
#include <math.h>
#include <setjmp.h>
#include <signal.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <time.h>
#include <unistd.h>

struct s { int a, b[3]; };
struct bits { unsigned a : 3, b : 13; int c : 16; };
struct packed { char c; int i; } __attribute__((packed));
struct unnamed { int k; union { int i; float f; }; };
struct flexible { int n; char d[]; };
_Static_assert(sizeof(int) == 4, "int");
static struct s x = { .b = { [1] = 5 }, .a = 2 };
static inline int twice(int a) { return a * 2; }
#define P(f, ...) printf(f, ##__VA_ARGS__)

static int get(const struct s *p) { return p->a * 10 + p->b[1]; }
static int go(int n) { static void *t[] = { &&a, &&b, &&c }; goto *t[n]; a: return 10; b: return 11; c: return 12; }
static int vla(int n) { int a[n], t = 0; for (int i = 0; i < n; i++) a[i] = i * i; for (int i = 0; i < n; i++) t += a[i]; return t; }
#ifdef __ns32k__
static int copy(int a) { int b; __asm__ volatile ("movd %1,%0" : "=r" (b) : "r" (a)); return b; }
#else
static int copy(int a) { return a; }
#endif

static void language(void)
{
	struct bits b = { 5, 4097, -3 };
	struct unnamed u = { 1 };
	bool yes = 256;

	P("init %d literal %d inline %d bool %d\n", get(&x), get(&(struct s){ 1, { 0, 2 } }), twice(21), yes);
	P("bits %d %d %d packed %d flexible %d\n", b.a, b.b, b.c, (int)sizeof(struct packed), (int)sizeof(struct flexible));
	u.f = 1.0f;
	P("unnamed %x goto %d vla %d statement %d asm %d\n", u.i, go(2), vla(5), ({ int z = 4; z * z; }), copy(77));
	P("none\n");
}

static void maths(void)
{
	static const double v[] = { 0, 1, -1, 0.75, 3.5, -3.5, 1048576.5, 4503599627370497.5, 1e300, -1e-300, 123456789.125 };
	double whole, part;
	int i, e;

	for (i = 0; i < (int)(sizeof v / sizeof *v); i++) {
		part = frexp(v[i], &e);
		P("%.17g: %.17g*2^%d", v[i], part, e);
		P(" %.17g", ldexp(part, e) - v[i]);
		part = modf(v[i], &whole);
		P(" %.17g+%.17g\n", whole, part + 0.0);
	}
	P("fmod %.17g %.17g %.17g %.17g %.17g\n", fmod(10, 3), fmod(-10, 3), fmod(5.5, -1.25), fmod(1e300, 7), fmod(0.3, 0.1));
	P("ldexp %d %d\n", ldexp(1, 5000) >= HUGE_VAL, ldexp(1, -5000) == 0);
	P("%g %g %g %g %d\n", DBL_MAX, DBL_MIN, DBL_EPSILON, FLT_MAX, (float)(1 + FLT_EPSILON) > 1);
}

static void numbers(void)
{
	char *end;
	div_t d = div(-17, 5);
	ldiv_t l = ldiv(17, -5);

	P("div %d %d %d %d labs %d %lld\n", d.quot, d.rem, (int)l.quot, (int)l.rem, (int)labs(-5), llabs(-123456789012LL));
	errno = 0;
	P("%lld", strtoll("9223372036854775807", NULL, 10)); P(" %d", errno == ERANGE);
	P(" %lld", strtoll("-9223372036854775808", NULL, 10)); P(" %d", errno == ERANGE);
	P(" %lld", strtoll("9223372036854775808x", &end, 10)); P(" %d %s\n", errno == ERANGE, end);
	P("%lld", strtoll("-99999999999999999999", NULL, 10));
	P(" %llu", strtoull("99999999999999999999", NULL, 10)); P(" %llx", strtoull("0xfedcba9876543210", NULL, 0));
	P(" %lld '%s'", strtoll("-z", &end, 10), "-z"); P(" %s\n", end);
	errno = 0; P("%d", strtod("-1e999", NULL) <= -HUGE_VAL); P(" %d", errno == ERANGE);
	errno = 0; P(" %d", strtod("1e-999", NULL) == 0); P(" %d", errno == ERANGE);
	errno = 0; P(" %.17g", strtod("1.7976931348623157e308", NULL)); P(" %.17g", strtod("2.2250738585072014e-308", NULL)); P(" %d\n", errno);
	P("%d %d\n", (int)strtol("-0x7f", NULL, 0), (int)strtol(" -zz", NULL, 36));
	P("%" PRId64 " %" PRIu32 " %" PRIX64 "\n", INT64_MIN, UINT32_MAX, UINT64_C(0xABCDEF0123456789));
}

static void strings(void)
{
	char line[] = "  one, two,,three ", *word;

	for (word = strtok(line, " ,"); word; word = strtok(NULL, " ,"))
		P("[%s]", word);
	P(" %d\n", strtok(NULL, " ") == NULL);
	P("%d %d %d %d %d\n", strcasecmp("Panos", "pANOS"), strcasecmp("a", "B") < 0, strncasecmp("abX", "ABy", 2),
	    strcoll("a", "b") < 0, (int)strxfrm(line, "hello", 3));
	P("%s %s\n", line, setlocale(LC_ALL, "C"));
}

static void dates(void)
{
	static const char *const formats[] = { "%a %A %b %B %c", "%d %D %e %F %H %I %j %m %M", "%p %r %R %S %T %u %U %w %W",
	    "%x %X %y %Y %C %% %h" };
	struct tm tm = { 0 };
	unsigned int sum = 0;
	time_t t = 535464000, u;		/* 20 December 1986 */
	char text[100];
	int i;

	P("%s%s", ctime(&t), asctime(gmtime(&t)));
	for (i = 0; i < 4; i++) {
		P("%d", (int)strftime(text, sizeof text, formats[i], localtime(&t)));
		P(" %s\n", text);
	}
	P("short %d\n", (int)strftime(text, 4, "%Y", gmtime(&t)));
	for (t = -2100000000, i = 0; t < 2100000000 - 7654321; t += 7654321, i++) {
		tm = *gmtime(&t);
		sum = sum * 31 + tm.tm_sec + tm.tm_min * 60 + tm.tm_hour * 3600 + tm.tm_mday * 100000 + tm.tm_mon * 7 + tm.tm_year +
		    tm.tm_wday * 11 + tm.tm_yday * 13;
		if ((u = mktime(&tm)) != t)
			P("mktime %d %d\n", (int)t, (int)u);
	}
	P("%d dates, %u\n", i, sum);
	memset(&tm, 0, sizeof tm);
	tm.tm_year = 87, tm.tm_mon = 13, tm.tm_mday = 30, tm.tm_hour = -5;
	t = mktime(&tm);
	P("%s%g\n", asctime(&tm), difftime(t, 0));
}

static void scanning(void)
{
	int a = 0, b = 0, c = 0, n = 0, r;
	short h = 0;
	unsigned char hh = 0;
	long long q = 0;
	float f = 0;
	double d = 0, e = 0;
	char s[40] = "", t[40] = "", u[40] = "";
	FILE *file;

	r = sscanf("  12 -0x1F 017,99", "%d %i %i,%n", &a, &b, &c, &n); P("%d: %d %d %d %d\n", r, a, b, c, n);
	r = sscanf("1.5 -2.5e3 .25", "%f%lf %lg", &f, &d, &e); P("%d: %g %g %g\n", r, f, d, e);
	r = sscanf("70000 300 -9000000000", "%hd %hhu %lld", &h, &hh, &q); P("%d: %d %d %lld\n", r, h, hh, q);
	r = sscanf("key=some value]x", "%[a-z]=%[^]]%c", s, t, u); u[1] = 0; P("%d: %s|%s|%s\n", r, s, t, u);
	r = sscanf("12345678 abcdef", "%3d%*2d%d %4s%2c", &a, &b, s, t); t[2] = 0; P("%d: %d %d %s %s\n", r, a, b, s, t);
	P("%d %d %d %d\n", sscanf("", "%d", &a), sscanf("x", "%d", &a), sscanf("5 x", "%d %d", &a, &b), sscanf("50%", "%d%%", &a));
	file = fopen("store:scan", "w");
	fprintf(file, "10 20 word\n3.5 30\nlast");
	fclose(file);
	file = fopen("store:scan", "r");
	r = fscanf(file, "%d %d %s", &a, &b, s); P("%d: %d %d %s\n", r, a, b, s);
	r = fscanf(file, "%lf %d%c", &d, &c, t); P("%d: %g %d %d\n", r, d, c, t[0]);
	r = fscanf(file, "%s", s); P("%d: %s", r, s); P(" %d\n", fscanf(file, "%s", s));
	fclose(file);
}

static void files(void)
{
	FILE *f;
	fpos_t position;
	char line[40], name[L_tmpnam];

	f = fopen("store:one", "w");
	setvbuf(f, NULL, _IONBF, 0);
	fputs("first\n", f); fgetpos(f, &position); fputs("second\n", f);
	fclose(f);
	P("rename %d", rename("store:one", "store:two"));
	P(" %d %d\n", access("store:one", R_OK), access("store:two", R_OK));
	f = fopen("store:two", "r");
	fsetpos(f, &position); fgets(line, 40, f); P("%s", line);
	fclose(f);
	P("remove %d", remove("store:two")); P(" %d", access("store:two", R_OK)); P(" %d", remove("store:two"));
	P(" %d\n", unlink("store:scan"));
	P("tmpnam %d", tmpnam(name) == name); f = fopen(name, "w"); P(" %d", f != NULL); fclose(f); P(" %d\n", remove(name));
	setvbuf(stdout, NULL, _IONBF, 0); P("no buffer\n");
	setvbuf(stdout, NULL, _IOFBF, BUFSIZ); P("a buffer\n");
}

static jmp_buf env;
static void deep(int n) { if (n) deep(n - 1); else longjmp(env, 7); }
static void last(void) { P("last\n"); }
static void first(void) { P("first of the functions at exit\n"); }

int main(int argc, char **argv)
{
	clock_t start = clock(), now;
	int i, many = 0, r;

	language();
	maths();
	numbers();
	strings();
	dates();
	scanning();
	files();
	for (i = 0; i < 3000; i++)
		many += (r = rand()) > RAND_MAX / 2;
	P("rand %d\n", many > 1300 && many < 1700);
	now = clock();
	P("clock %d\n", start != -1 && now >= start);
	if ((r = setjmp(env)) == 0)
		deep(10);
	P("jumped %d\n", r);
	atexit(last);
	atexit(first);
	return 0;
}
