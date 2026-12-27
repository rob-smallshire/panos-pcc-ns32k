/* Files, and the functions we add to Acorn's library, on the real thing */
#include <setjmp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static jmp_buf env;
static void deep(int n) { if (n == 0) longjmp(env, 42); deep(n - 1); }
static int order(const void *a, const void *b) { return *(const int *)a - *(const int *)b; }

int main(int argc, char **argv)
{
	FILE *f; int i, bad = 0; long at; static int v[50]; char line[80], *p, *q;

	printf("args %d %s\n", argc, argc > 1 ? argv[1] : "none");
	if ((f = tmpfile()) == NULL) { printf("tmpfile failed\n"); return 1; }
	for (i = 0; i < 2000; i++) putw(i * 7919, f);
	at = ftell(f); fseek(f, 400L, SEEK_SET); printf("at %ld word %d\n", at, getw(f));
	rewind(f); for (i = 0; i < 2000; i++) if (getw(f) != i * 7919) bad++;
	i = getw(f); printf("bad %d eof %d %d\n", bad, i, feof(f) != 0);
	fseek(f, 800L, SEEK_SET); putw(-5, f); fseek(f, 796L, SEEK_SET); printf("update %d", getw(f) == 199 * 7919); printf(" %d", getw(f)); printf(" %d\n", getw(f) == 201 * 7919); fclose(f);
	f = tmpfile(); fseek(f, 3000L, SEEK_SET); putw(7, f); fseek(f, 2996L, SEEK_SET); i = getw(f); printf("hole %d", i); printf(" %d", getw(f)); printf(" end %d\n", getw(f)); fclose(f);
	if ((f = fopen("store:lines", "w")) == NULL) return 1;
	for (i = 0; i < 5; i++) fprintf(f, "line %03d %-6s|%6.2f|%lld\n", i, "ab", i / 3.0, 123456789012345LL * i);
	fclose(f); f = fopen("store:lines", "r"); while (fgets(line, 80, f)) printf("%s", line); fclose(f);
	/* appending, and buffering chosen by the program */
	f = fopen("added", "w"); setvbuf(f, NULL, _IOFBF, BUFSIZ); fputs("abc", f); printf("eof %d ", feof(f)); fclose(f);
	f = fopen("added", "a"); fputs("def", f); fclose(f);
	f = fopen("added", "ab"); fclose(f);
	f = fopen("added", "a+"); fseek(f, 1L, SEEK_SET); i = getc(f); fseek(f, 0L, SEEK_SET); fputs("ghi", f); printf("%c %ld ", i, ftell(f));
	fseek(f, 0L, SEEK_SET); fgets(line, 80, f); printf("%s ", line); fseek(f, 2L, SEEK_SET); fputs("j", f); rewind(f); fgets(line, 80, f); printf("%s\n", line); fclose(f);
	remove("addnew"); f = fopen("addnew", "a"); fputs("new", f); fclose(f); f = fopen("addnew", "a+"); fputs("er", f); rewind(f); fgets(line, 80, f); printf("%s\n", line); fclose(f); remove("added"); remove("addnew");
	for (i = 0; i < 50; i++) v[i] = i * 37 % 50; qsort(v, 50, sizeof(int), order); for (i = bad = 0; i < 50; i++) bad += v[i] != i; printf("sorted %d\n", bad);
	free(NULL); p = realloc(NULL, 6); strcpy(p, "heap"); q = malloc(6); strcpy(q, "ok"); p = realloc(p, 3000); free(NULL); f = fopen("store:lines", "r"); printf("%s %s %d\n", p, q, f != NULL); fclose(f);
	if ((i = setjmp(env)) == 0) deep(10); printf("jumped %d\n", i);
	for (i = 0; (p = malloc(10000)) != NULL; i++) *p = 1; printf("memory %d\n", i > 20); fprintf(stderr, "heap %d0000\n", i);
	exit(0);
}
