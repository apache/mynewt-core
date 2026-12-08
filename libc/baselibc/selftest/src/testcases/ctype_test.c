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

#include <ctype.h>
#include <stdio.h>
#include <string.h>
#include "testutil/testutil.h"

/* Reference classification for the "C" locale */
static int
in_set(int c, const char *set)
{
    return c != 0 && strchr(set, c) != NULL;
}

#define UPPER "ABCDEFGHIJKLMNOPQRSTUVWXYZ"
#define LOWER "abcdefghijklmnopqrstuvwxyz"
#define DIGIT "0123456789"
#define PUNCT "!\"#$%&'()*+,-./:;<=>?@[\\]^_`{|}~"

TEST_CASE_SELF(ctype_test)
{
    int c;

    for (c = -1; c < 256; c++) {
        int upper = in_set(c, UPPER);
        int lower = in_set(c, LOWER);
        int digit = in_set(c, DIGIT);
        int punct = in_set(c, PUNCT);
        int space = c == ' ' || (c >= '\t' && c <= '\r');
        int cntrl = (c >= 0 && c < 0x20) || c == 0x7f;

        TEST_ASSERT(!!isupper(c) == upper);
        TEST_ASSERT(!!islower(c) == lower);
        TEST_ASSERT(!!isalpha(c) == (upper || lower));
        TEST_ASSERT(!!isdigit(c) == digit);
        TEST_ASSERT(!!isalnum(c) == (upper || lower || digit));
        TEST_ASSERT(!!isxdigit(c) == (digit || in_set(c, "abcdefABCDEF")));
        TEST_ASSERT(!!ispunct(c) == punct);
        TEST_ASSERT(!!isspace(c) == space);
        TEST_ASSERT(!!isblank(c) == (c == ' ' || c == '\t'));
        TEST_ASSERT(!!iscntrl(c) == cntrl);
        TEST_ASSERT(!!isprint(c) == (c >= 0x20 && c < 0x7f));
        TEST_ASSERT(!!isgraph(c) == (c > 0x20 && c < 0x7f));
        TEST_ASSERT(!!isascii(c) == (c >= 0 && c < 0x80));

        if (lower) {
            TEST_ASSERT(toupper(c) == c - 'a' + 'A');
        } else {
            TEST_ASSERT(toupper(c) == c);
        }
        if (upper) {
            TEST_ASSERT(tolower(c) == c - 'A' + 'a');
        } else {
            TEST_ASSERT(tolower(c) == c);
        }
    }
    /* EOF must be accepted */
    TEST_ASSERT(!isalpha(EOF));
    TEST_ASSERT(toupper(EOF) == EOF);
}
