/* Files, a character, a line and a large piece at a time */
#include "bench.h"
#define SIZE 20000
static char large[SIZE], line[100];

int main(void)
{
	FILE *f;
	int c, i;
	long n = 0;

	for (i = 0; i < SIZE; i++)
		large[i] = i % 50 == 49 ? '\n' : 'a' + i % 25;
	f = fopen("t1", "w");
	START
	for (i = 0; i < SIZE; i++)
		putc(large[i], f);
	fclose(f);
	REPORT("putc", SIZE, 0)
	f = fopen("t1", "r");
	START
	while ((c = getc(f)) != EOF)
		n += c;
	REPORT("getc", SIZE, n)
	fclose(f);
	f = fopen("t1", "r");
	START
	for (n = 0; n < SIZE / 50 && fgets(line, 100, f); n++)
		;
	REPORT("fgets", SIZE / 50, n)
	fclose(f);
	f = fopen("t2", "w");
	START
	for (i = 0; i < SIZE; i += 50) {
		large[i + 49] = 0;
		fputs(large + i, f);
	}
	fclose(f);
	REPORT("fputs", SIZE / 50, 0)
	f = fopen("t2", "w");
	START
	for (i = 0; i < 300; i++)
		fprintf(f, "%d %s\n", i, "text");
	fclose(f);
	REPORT("fprintf", 300, 0)
	f = fopen("t1", "w");
	START
	fwrite(large, 1, SIZE, f);
	fclose(f);
	REPORT("fwrite-large", 1, 0)
	f = fopen("t1", "r");
	START
	n = fread(large, 1, SIZE, f);
	REPORT("fread-large", 1, n)
	fclose(f);
	return 0;
}
