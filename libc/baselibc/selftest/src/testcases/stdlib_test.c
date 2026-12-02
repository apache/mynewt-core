/*
 * Licensed to the Apache Software Foundation (ASF) under one
 * or more contributor license agreements.  See the NOTICE file
 * distributed with this work for additional information
 * regarding copyright ownership.  The ASF licenses this file
 * to you under the Apache License, Version 2.0 (the
 * "License"); you may not use this file except in compliance
 * with the License.  You may obtain a copy of the License at
 *
 *  http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing,
 * software distributed under the License is distributed on an
 * "AS IS" BASIS, WITHOUT WARRANTIES OR CONDITIONS OF ANY
 * KIND, either express or implied.  See the License for the
 * specific language governing permissions and limitations
 * under the License.
 */

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "testutil/testutil.h"

TEST_CASE_SELF(malloc_test)
{
    uint8_t *p;
    uint8_t *q;
    size_t i;

    p = malloc(10);
    TEST_ASSERT_FATAL(p != NULL);
    /* Memory is aligned for any type */
    TEST_ASSERT(((uintptr_t)p % sizeof(void *)) == 0);
    memset(p, 0xa5, 10);

    q = malloc(100);
    TEST_ASSERT_FATAL(q != NULL);
    /* Blocks don't overlap */
    TEST_ASSERT(q >= p + 10 || q + 100 <= p);
    free(q);
    free(p);

    free(NULL);

    /* Huge request fails */
    TEST_ASSERT(malloc(SIZE_MAX) == NULL);
    TEST_ASSERT(malloc(SIZE_MAX - 8) == NULL);

    /* Many small blocks, all distinct and usable */
    {
        uint8_t *blocks[16];

        for (i = 0; i < 16; i++) {
            blocks[i] = malloc(i + 1);
            TEST_ASSERT_FATAL(blocks[i] != NULL);
            memset(blocks[i], (int)i, i + 1);
        }
        for (i = 0; i < 16; i++) {
            TEST_ASSERT(blocks[i][i] == i);
            free(blocks[i]);
        }
    }
}

TEST_CASE_SELF(calloc_test)
{
    uint8_t *p;
    size_t i;

    p = malloc(64);
    TEST_ASSERT_FATAL(p != NULL);
    memset(p, 0xff, 64);
    free(p);

    /* calloc memory is zeroed even when reusing freed block */
    p = calloc(8, 8);
    TEST_ASSERT_FATAL(p != NULL);
    for (i = 0; i < 64; i++) {
        TEST_ASSERT(p[i] == 0);
    }
    free(p);

    /* Multiplication overflow is detected */
    TEST_ASSERT(calloc(SIZE_MAX / 2 + 2, 2) == NULL);
    TEST_ASSERT(calloc(2, SIZE_MAX / 2 + 2) == NULL);
}

TEST_CASE_SELF(realloc_test)
{
    char *p;
    char *q;

    /* realloc(NULL, n) works as malloc */
    p = realloc(NULL, 4);
    TEST_ASSERT_FATAL(p != NULL);
    memcpy(p, "abc", 4);

    /* Grow keeps contents */
    q = realloc(p, 200);
    TEST_ASSERT_FATAL(q != NULL);
    TEST_ASSERT(strcmp(q, "abc") == 0);
    memset(q + 4, 'x', 196);

    /* Shrink keeps contents */
    p = realloc(q, 3);
    TEST_ASSERT_FATAL(p != NULL);
    TEST_ASSERT(memcmp(p, "abc", 3) == 0);

    /* Failure leaves original block intact */
    q = realloc(p, SIZE_MAX - 8);
    TEST_ASSERT(q == NULL);
    TEST_ASSERT(memcmp(p, "abc", 3) == 0);

    free(p);
}

static int
int_cmp(const void *a, const void *b)
{
    int x = *(const int *)a;
    int y = *(const int *)b;

    return (x > y) - (x < y);
}

TEST_CASE_SELF(qsort_test)
{
    int arr[] = { 5, -3, 9, 0, 5, 2, -7, 100, 1, 1 };
    int sorted[] = { -7, -3, 0, 1, 1, 2, 5, 5, 9, 100 };
    int big[200];
    int key;
    int *found;
    size_t n = sizeof(arr) / sizeof(arr[0]);
    size_t i;

    qsort(arr, n, sizeof(arr[0]), int_cmp);
    TEST_ASSERT(memcmp(arr, sorted, sizeof(arr)) == 0);

    /* Empty and single element arrays */
    qsort(arr, 0, sizeof(arr[0]), int_cmp);
    qsort(arr, 1, sizeof(arr[0]), int_cmp);
    TEST_ASSERT(arr[0] == -7);

    /* Reverse ordered input */
    for (i = 0; i < 200; i++) {
        big[i] = 200 - (int)i;
    }
    qsort(big, 200, sizeof(big[0]), int_cmp);
    for (i = 0; i < 200; i++) {
        TEST_ASSERT(big[i] == (int)i + 1);
    }

    for (i = 0; i < n; i++) {
        key = sorted[i];
        found = bsearch(&key, sorted, n, sizeof(sorted[0]), int_cmp);
        TEST_ASSERT_FATAL(found != NULL);
        TEST_ASSERT(*found == key);
    }
    key = 3;
    TEST_ASSERT(bsearch(&key, sorted, n, sizeof(sorted[0]), int_cmp) == NULL);
    key = -100;
    TEST_ASSERT(bsearch(&key, sorted, n, sizeof(sorted[0]), int_cmp) == NULL);
    key = 1000;
    TEST_ASSERT(bsearch(&key, sorted, n, sizeof(sorted[0]), int_cmp) == NULL);
    TEST_ASSERT(bsearch(&key, sorted, 0, sizeof(sorted[0]), int_cmp) == NULL);
}

TEST_CASE_SELF(rand_test)
{
    long a[4];
    int i;
    int r;

    /* Same seed gives same sequence */
    srand48(1234);
    for (i = 0; i < 4; i++) {
        a[i] = lrand48();
        TEST_ASSERT(a[i] >= 0 && a[i] <= 0x7fffffffL);
    }
    srand48(1234);
    for (i = 0; i < 4; i++) {
        TEST_ASSERT(lrand48() == a[i]);
    }

    /* Known first values of the POSIX rand48 generator for seed 0 */
    srand48(0);
    TEST_ASSERT(lrand48() == 366850414L);
    TEST_ASSERT(mrand48() == -1074162815L);

    srand(7);
    r = rand();
    TEST_ASSERT(r >= 0 && r <= RAND_MAX);
    srand(7);
    TEST_ASSERT(rand() == r);

    srandom(7);
    TEST_ASSERT(random() == r);
}

TEST_CASE_SELF(abs_test)
{
    TEST_ASSERT(abs(-5) == 5);
    TEST_ASSERT(abs(5) == 5);
    TEST_ASSERT(labs(-5L) == 5L);
    TEST_ASSERT(llabs(-5000000000LL) == 5000000000LL);
}

TEST_CASE_SELF(memfile_test)
{
    struct MemFile mf;
    char buf[8];
    FILE *f;

    memset(buf, 0, sizeof(buf));
    f = fmemopen_w(&mf, buf, 5);
    TEST_ASSERT_FATAL(f != NULL);
    fprintf(f, "%d", 12);
    fputs("abcdef", f);
    /* Stops at buffer size, no terminator written */
    TEST_ASSERT(memcmp(buf, "12abc", 5) == 0);
    TEST_ASSERT(buf[5] == 0);
}
