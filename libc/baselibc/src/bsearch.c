/*
 * bsearch.c
 */

#include <stdlib.h>

void *bsearch(const void *key, const void *base, size_t nmemb,
              size_t size, int (*cmp) (const void *, const void *))
{
    size_t mididx;
    const void *midobj;
    int diff;

    while (nmemb) {
        mididx = nmemb / 2;
        midobj = base + mididx * size;
        diff = cmp(key, midobj);

        if (diff == 0) {
            return (void *)midobj;
        }

        if (diff > 0) {
            base = midobj + size;
            nmemb -= mididx + 1;
        } else {
            nmemb = mididx;
        }
    }

    return NULL;
}
