#ifndef _STRING_H
#define _STRING_H
#include <stddef.h>
/* PCC's functions that replace Acorn's have other names for the linker: see stdlib.h */
#ifndef _RENAMED
#define _RENAMED(name) __asm__("_ansi_" name)
#endif
void *memchr(const void *, int, size_t);
int memcmp(const void *, const void *, size_t);
void *memcpy(void *, const void *, size_t);
void *memmove(void *, const void *, size_t);
void *memset(void *, int, size_t);
char *strcat(char *, const char *) _RENAMED("strcat");
char *strchr(const char *, int);
int strcmp(const char *, const char *) _RENAMED("strcmp");
char *strcpy(char *, const char *) _RENAMED("strcpy");
size_t strcspn(const char *, const char *);
char *strdup(const char *);
char *strerror(int);
size_t strlen(const char *) _RENAMED("strlen");
char *strncat(char *, const char *, size_t) _RENAMED("strncat");
int strncmp(const char *, const char *, size_t) _RENAMED("strncmp");
char *strncpy(char *, const char *, size_t) _RENAMED("strncpy");
char *strpbrk(const char *, const char *);
char *strrchr(const char *, int);
size_t strspn(const char *, const char *);
char *strstr(const char *, const char *);
char *strtok(char *, const char *);
int strcoll(const char *, const char *);
size_t strxfrm(char *, const char *, size_t);
#endif
