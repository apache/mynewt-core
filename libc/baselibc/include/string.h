/*
 * string.h
 */

#ifndef _STRING_H
#define _STRING_H

#include <klibc/extern.h>
#include <klibc/inline.h>
#include <klibc/visibility.h>
#include <stddef.h>

#if __BASELIBC_MISC_VISIBLE
#include <strings.h>
#endif

#ifdef __cplusplus
extern "C" {
#endif

__extern void *memchr(const void *, int, size_t);
__extern int memcmp(const void *, const void *, size_t);
__extern void *memcpy(void *, const void *, size_t);
__extern void *memmove(void *, const void *, size_t);
__extern void *memset(void *, int, size_t);
__extern char *strcat(char *, const char *);
__extern char *strchr(const char *, int);
__extern char *strrchr(const char *, int);
__extern int strcmp(const char *, const char *);
__extern char *strcpy(char *, const char *);
__extern size_t strcspn(const char *, const char *);
__extern size_t strlen(const char *);
__extern char *strncat(char *, const char *, size_t);
__extern int strncmp(const char *, const char *, size_t);
__extern char *strncpy(char *, const char *, size_t);
__extern char *strpbrk(const char *, const char *);
__extern size_t strspn(const char *, const char *);
__extern char *strstr(const char *, const char *);
__extern char *strtok(char *, const char *);

/* baselibc has no error strings */
__extern_inline char *strerror(int errnum)
{
    return (char *)"error_str";
}

#if __BASELIBC_MISC_VISIBLE || __BASELIBC_POSIX_VISIBLE
__extern void *memccpy(void *, const void *, int, size_t);
__extern char *strtok_r(char *, const char *, char **);
#endif

#if __BASELIBC_MISC_VISIBLE || __BASELIBC_POSIX_VISIBLE >= 200809 || \
    __BASELIBC_XSI_VISIBLE >= 4
__extern char *strdup(const char *);
#endif

#if __BASELIBC_POSIX_VISIBLE >= 200809
__extern char *strndup(const char *, size_t);
__extern size_t strnlen(const char *, size_t);
#endif

#if __BASELIBC_MISC_VISIBLE
__extern size_t strlcat(char *, const char *, size_t);
__extern size_t strlcpy(char *, const char *, size_t);
__extern char *strsep(char **, const char *);
__extern char *strnstr(const char *, const char *, size_t);
__extern void memswap(void *, void *, size_t);
#endif

#if __BASELIBC_GNU_VISIBLE
__extern void *memrchr(const void *, int, size_t);
__extern void *memmem(const void *, size_t, const void *, size_t);
#endif

/* Some dummy functions to avoid errors with C++ cstring */
inline static int strcoll(const char *s1, const char *s2)
{
    return strcmp(s1, s2);
}

inline static size_t strxfrm(char *dest, const char *src, size_t n)
{
    strncpy(dest, src, n);
    return strlen(src);
}

#ifdef __cplusplus
}
#endif

#endif /* _STRING_H */
