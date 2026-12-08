/*
 * strrchr.c
 */

#include <string.h>

char *strrchr(const char *s, int c)
{
    const char *found = NULL;

    /* Terminating NUL is part of the string, it can be searched for too */
    do {
        if (*s == (char)c) {
            found = s;
        }
    } while (*s++);

    return (char *)found;
}
