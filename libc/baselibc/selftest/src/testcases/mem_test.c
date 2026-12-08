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

#include <string.h>
#include <strings.h>
#include "testutil/testutil.h"

TEST_CASE_SELF(memcpy_test)
{
    char src[40];
    char dst[48];
    size_t len;
    size_t off;
    size_t i;

    for (i = 0; i < sizeof(src); i++) {
        src[i] = (char)(i + 1);
    }

    /* All lengths and destination alignments */
    for (off = 0; off < 4; off++) {
        for (len = 0; len <= sizeof(src) - 4; len++) {
            memset(dst, 0xa5, sizeof(dst));
            TEST_ASSERT(memcpy(dst + off, src + 1, len) == dst + off);
            TEST_ASSERT(memcmp(dst + off, src + 1, len) == 0);
            for (i = 0; i < off; i++) {
                TEST_ASSERT(dst[i] == (char)0xa5);
            }
            for (i = off + len; i < sizeof(dst); i++) {
                TEST_ASSERT(dst[i] == (char)0xa5);
            }
        }
    }
}

TEST_CASE_SELF(memmove_test)
{
    char buf[16];

    /* Overlap, destination after source */
    memcpy(buf, "0123456789", 11);
    TEST_ASSERT(memmove(buf + 2, buf, 8) == buf + 2);
    TEST_ASSERT(memcmp(buf, "0101234567", 10) == 0);

    /* Overlap, destination before source */
    memcpy(buf, "0123456789", 11);
    TEST_ASSERT(memmove(buf, buf + 3, 7) == buf);
    TEST_ASSERT(memcmp(buf, "3456789789", 10) == 0);

    /* Zero length */
    memcpy(buf, "abc", 4);
    TEST_ASSERT(memmove(buf, buf + 1, 0) == buf);
    TEST_ASSERT(strcmp(buf, "abc") == 0);
}

TEST_CASE_SELF(memset_test)
{
    unsigned char buf[40];
    size_t len;
    size_t off;
    size_t i;

    for (off = 0; off < 4; off++) {
        for (len = 0; len <= sizeof(buf) - 4; len++) {
            memset(buf, 0, sizeof(buf));
            /* Only the low byte of c is used */
            TEST_ASSERT(memset(buf + off, 0x1a5, len) == buf + off);
            for (i = 0; i < sizeof(buf); i++) {
                if (i >= off && i < off + len) {
                    TEST_ASSERT(buf[i] == 0xa5);
                } else {
                    TEST_ASSERT(buf[i] == 0);
                }
            }
        }
    }
}

TEST_CASE_SELF(memcmp_test)
{
    TEST_ASSERT(memcmp("abc", "abc", 3) == 0);
    TEST_ASSERT(memcmp("abc", "abd", 3) < 0);
    TEST_ASSERT(memcmp("abd", "abc", 3) > 0);
    TEST_ASSERT(memcmp("abc", "abd", 2) == 0);
    TEST_ASSERT(memcmp("a", "b", 0) == 0);
    /* Bytes compare as unsigned char */
    TEST_ASSERT(memcmp("\x80", "\x01", 1) > 0);
    /* Embedded NUL does not stop comparison */
    TEST_ASSERT(memcmp("a\0b", "a\0c", 3) < 0);
}

TEST_CASE_SELF(memchr_test)
{
    const char buf[] = "abcabc\x80";

    TEST_ASSERT(memchr(buf, 'b', 6) == buf + 1);
    TEST_ASSERT(memchr(buf, 'd', 6) == NULL);
    TEST_ASSERT(memchr(buf, 'a', 0) == NULL);
    TEST_ASSERT(memchr(buf, '\0', sizeof(buf)) == buf + 7);
    /* c is converted to unsigned char */
    TEST_ASSERT(memchr(buf, 0x180, sizeof(buf)) == buf + 6);

    TEST_ASSERT(memrchr(buf, 'b', 6) == buf + 4);
    TEST_ASSERT(memrchr(buf, 'b', 2) == buf + 1);
    TEST_ASSERT(memrchr(buf, 'd', 6) == NULL);
    TEST_ASSERT(memrchr(buf, 'a', 0) == NULL);
}

TEST_CASE_SELF(memmem_test)
{
    const char buf[] = "aababcabcd";

    TEST_ASSERT(memmem(buf, 10, "abc", 3) == buf + 3);
    TEST_ASSERT(memmem(buf, 10, "abcd", 4) == buf + 6);
    TEST_ASSERT(memmem(buf, 9, "abcd", 4) == NULL);
    TEST_ASSERT(memmem(buf, 10, "x", 1) == NULL);
    TEST_ASSERT(memmem(buf, 2, "aab", 3) == NULL);
    TEST_ASSERT(memmem(buf, 10, "d", 1) == buf + 9);
    /* Empty needle matches at the beginning */
    TEST_ASSERT(memmem(buf, 10, "", 0) == buf);
    TEST_ASSERT(memmem(buf, 0, "", 0) == buf);
    TEST_ASSERT(memmem(buf, 0, "a", 1) == NULL);
}

TEST_CASE_SELF(memccpy_test)
{
    char dst[16];

    memset(dst, 'x', sizeof(dst));
    TEST_ASSERT(memccpy(dst, "abc:def", ':', 7) == dst + 4);
    TEST_ASSERT(memcmp(dst, "abc:xx", 6) == 0);

    memset(dst, 'x', sizeof(dst));
    TEST_ASSERT(memccpy(dst, "abcdef", ':', 3) == NULL);
    TEST_ASSERT(memcmp(dst, "abcx", 4) == 0);
}

TEST_CASE_SELF(memswap_test)
{
    char a[] = "12345";
    char b[] = "abcde";

    memswap(a, b, 3);
    TEST_ASSERT(strcmp(a, "abc45") == 0);
    TEST_ASSERT(strcmp(b, "123de") == 0);
}

TEST_CASE_SELF(bzero_test)
{
    char buf[8] = "abcdefg";

    bzero(buf + 1, 3);
    TEST_ASSERT(memcmp(buf, "a\0\0\0efg", 8) == 0);
}
