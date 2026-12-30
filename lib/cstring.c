/* What Acorn's C library lacks of <string.h> and <ctype.h>. It has strcat, strncat, strncmp,
 * strncpy, tolower and toupper. Its strcmp, strcpy and strlen are slower. */
#include <ctype.h>
#include <stdlib.h>
#include <string.h>

/*
 * The next eight, but for memset, use the 32016's string instructions, which take R0 to R2 for the count and the two addresses. Each argument is taken from
 * its place on the stack, as PCC may already have put the operands of an asm into those registers. A double word takes 30 cycles, and
 * so does a byte; the best loop in C takes about 100 for either. An odd address costs little more.
 */
void *memcpy(void *to, const void *from, size_t n)
{
	__asm__("movd 20(fp),r0\n"
	    "	lshd -2,r0\n"
	    "	movd 16(fp),r1\n"
	    "	movd 12(fp),r2\n"
	    "	movsd\n"
	    "	movqd 3,r0\n"
	    "	andd 20(fp),r0\n"
	    "	movsb" : : : "r0", "r1", "r2");
	return to;
}

void *memmove(void *to, const void *from, size_t n)
{
	if ((char *)to <= (const char *)from || (char *)to >= (const char *)from + n)
		return memcpy(to, from, n);
	/* from the last byte to the first */
	__asm__("movd 20(fp),r0\n"
	    "	movd 16(fp),r1\n"
	    "	addd r0,r1\n"
	    "	addqd -1,r1\n"
	    "	movd 12(fp),r2\n"
	    "	addd r0,r2\n"
	    "	addqd -1,r2\n"
	    "	andd 3,r0\n"
	    "	movsb b\n"
	    "	movd 20(fp),r0\n"
	    "	lshd -2,r0\n"
	    "	addqd -3,r1\n"
	    "	addqd -3,r2\n"
	    "	movsd b" : : : "r0", "r1", "r2");
	return to;
}

int memcmp(const void *a, const void *b, size_t n)
{
	int order;

	__asm__("movd 20(fp),r0\n"
	    "	lshd -2,r0\n"
	    "	movd 12(fp),r1\n"
	    "	movd 16(fp),r2\n"
	    "	cmpqd 0,r0\n"
	    "	beq .Lcmp1\n"
	    "	cmpsd\n"
	    "	beq .Lcmp1\n"
	    "	movqd 4,r0\n"		/* the two that differ are at R1 and R2 */
	    "	br .Lcmp2\n"
	    ".Lcmp1:\n"
	    "	movqd 3,r0\n"
	    "	andd 20(fp),r0\n"
	    "	cmpqd 0,r0\n"
	    "	beq .Lcmp3\n"
	    ".Lcmp2:\n"
	    "	cmpsb\n"
	    "	movqd 0,r0\n"
	    "	beq .Lcmp3\n"
	    "	movzbd 0(r1),r0\n"
	    "	movzbd 0(r2),r1\n"
	    "	subd r1,r0\n"
	    ".Lcmp3:\n"
	    "	movd r0,%0" : "=r" (order) : : "r0", "r1", "r2");
	return order;
}

void *memset(void *to, int c, size_t n)
{
	unsigned int word = (unsigned char)c * 0x01010101U, *t = to;
	char *last;

	for (; n >= 32; n -= 32, t += 8) {
		t[0] = word;
		t[1] = word;
		t[2] = word;
		t[3] = word;
		t[4] = word;
		t[5] = word;
		t[6] = word;
		t[7] = word;
	}
	for (; n >= 4; n -= 4)
		*t++ = word;
	last = (char *)t;
	while (n--)
		*last++ = (char)c;
	return to;
}

/* With "u" they stop at the byte that is in R4, which the caller wants back. R0 is then as many as were left, that one among them */
void *memchr(const void *s, int c, size_t n)
{
	void *found;

	__asm__("movd r4,tos\n"
	    "	movzbd 16(fp),r4\n"
	    "	movd 20(fp),r0\n"
	    "	movd 12(fp),r1\n"
	    "	skpsb u\n"
	    "	movd tos,r4\n"
	    "	cmpqd 0,r0\n"
	    "	bne .Lchr1\n"
	    "	movqd 0,r1\n"
	    ".Lchr1:\n"
	    "	movd r1,%0" : "=r" (found) : : "r0", "r1", "r2");
	return found;
}

size_t strlen(const char *s)
{
	size_t n;

	__asm__("movd r4,tos\n"
	    "	movqd 0,r4\n"
	    "	movqd -1,r0\n"
	    "	movd 12(fp),r1\n"
	    "	skpsb u\n"
	    "	movd tos,r4\n"
	    "	subd 12(fp),r1\n"
	    "	movd r1,%0" : "=r" (n) : : "r0", "r1", "r2");
	return n;
}

char *strcpy(char *to, const char *from)
{
	__asm__("movd r4,tos\n"
	    "	movqd 0,r4\n"
	    "	movqd -1,r0\n"
	    "	movd 16(fp),r1\n"
	    "	movd 12(fp),r2\n"
	    "	movsb u\n"		/* it doesn't move the zero */
	    "	movqb 0,0(r2)\n"
	    "	movd tos,r4" : : : "r0", "r1", "r2");
	return to;
}

/* It stops where the strings differ, or at the end of a, and then R1 and R2 are at the bytes that decide */
int strcmp(const char *a, const char *b)
{
	int order;

	__asm__("movd r4,tos\n"
	    "	movqd 0,r4\n"
	    "	movqd -1,r0\n"
	    "	movd 12(fp),r1\n"
	    "	movd 16(fp),r2\n"
	    "	cmpsb u\n"
	    "	movd tos,r4\n"
	    "	movzbd 0(r1),r0\n"
	    "	movzbd 0(r2),r1\n"
	    "	subd r1,r0\n"
	    "	movd r0,%0" : "=r" (order) : : "r0", "r1", "r2");
	return order;
}

char *strchr(const char *s, int c)
{
	for (;; s++) {
		if (*s == (char)c)
			return (char *)s;
		if (*s == 0)
			return NULL;
	}
}

char *strrchr(const char *s, int c)
{
	const char *found = NULL;

	do {
		if (*s == (char)c)
			found = s;
	} while (*s++);
	return (char *)found;
}

char *strdup(const char *s)
{
	size_t n = strlen(s) + 1;
	char *p = malloc(n);

	return p ? memcpy(p, s, n) : NULL;
}

size_t strspn(const char *s, const char *set)
{
	size_t n;

	for (n = 0; s[n] && strchr(set, s[n]); n++)
		;
	return n;
}

size_t strcspn(const char *s, const char *set)
{
	size_t n;

	for (n = 0; s[n] && !strchr(set, s[n]); n++)
		;
	return n;
}

char *strpbrk(const char *s, const char *set)
{
	s += strcspn(s, set);
	return *s ? (char *)s : NULL;
}

char *strstr(const char *s, const char *want)
{
	size_t n = strlen(want);

	for (;; s++) {
		if (strncmp(s, want, n) == 0)
			return (char *)s;
		if (*s == 0)
			return NULL;
	}
}

char *strerror(int number)
{
	return number ? "input or output error" : "no error";
}

int isupper(int c) { return c >= 'A' && c <= 'Z'; }
int islower(int c) { return c >= 'a' && c <= 'z'; }
int isalpha(int c) { return isupper(c) || islower(c); }
int isdigit(int c) { return c >= '0' && c <= '9'; }
int isalnum(int c) { return isalpha(c) || isdigit(c); }
int isxdigit(int c) { return isdigit(c) || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F'); }
int isspace(int c) { return c == ' ' || (c >= 9 && c <= 13); }
int iscntrl(int c) { return (c >= 0 && c < 32) || c == 127; }
int isprint(int c) { return c >= 32 && c < 127; }
int isgraph(int c) { return c > 32 && c < 127; }
int ispunct(int c) { return isgraph(c) && !isalnum(c); }
