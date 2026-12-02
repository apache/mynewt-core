/*
 * rand.c
 *
 * ISO C rand() and srand() on top of the rand48 generator
 */

#include <stdlib.h>

int rand(void)
{
    return (int)lrand48();
}

void srand(unsigned int seed)
{
    srand48(seed);
}
