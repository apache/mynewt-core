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

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <os/mynewt.h>
#include "testutil/testutil.h"

/*
 * Formats with snprintf() and checks both the output and the return value
 * (number of characters that would have been written).
 */
#define CHECK_FMT(exp, ...)                                     \
    do {                                                        \
        char buf_[64];                                          \
        int rc_;                                                \
        memset(buf_, 0x5a, sizeof(buf_));                       \
        rc_ = snprintf(buf_, sizeof(buf_), __VA_ARGS__);        \
        TEST_ASSERT(rc_ == (int)strlen(exp));                   \
        TEST_ASSERT(strcmp(buf_, (exp)) == 0);                  \
    } while (0)

TEST_CASE_SELF(printf_int_test)
{
    CHECK_FMT("0", "%d", 0);
    CHECK_FMT("-123 456", "%d %i", -123, 456);
    CHECK_FMT("-2147483648", "%d", (int)(-2147483647 - 1));
    CHECK_FMT("4294967295", "%u", 4294967295U);
    CHECK_FMT("ff FF 17", "%x %X %o", 255, 255, 15);
    CHECK_FMT("-1 18446744073709551615", "%ld %llu", -1L,
              18446744073709551615ULL);
    CHECK_FMT("-9223372036854775807", "%lld", -9223372036854775807LL);
    CHECK_FMT("12345", "%zu", (size_t)12345);
}

TEST_CASE_SELF(printf_flags_test)
{
    /* Width, zero padding and left alignment */
    CHECK_FMT("   42", "%5d", 42);
    CHECK_FMT("00042", "%05d", 42);
    CHECK_FMT("42   |", "%-5d|", 42);
    CHECK_FMT("-0042", "%05d", -42);
    CHECK_FMT("  -42", "%5d", -42);
    CHECK_FMT("   42", "%*d", 5, 42);
    /* Width smaller than number */
    CHECK_FMT("12345", "%3d", 12345);
    /* Alternate form */
    CHECK_FMT("0x1f 0X1F 017", "%#x %#X %#o", 31, 31, 15);
    CHECK_FMT("0x001f", "%#06x", 31);
}

TEST_CASE_SELF(printf_str_test)
{
    CHECK_FMT("abc", "%s", "abc");
    CHECK_FMT("  abc|abc  |", "%5s|%-5s|", "abc", "abc");
    CHECK_FMT("x", "%c", 'x');
    CHECK_FMT("100%", "%d%%", 100);
    CHECK_FMT("", "%s", "");
    CHECK_FMT("a b", "a %s", "b");
}

TEST_CASE_SELF(printf_prec_test)
{
    static const char unterminated[3] = { 'a', 'b', 'c' };
    char long_str[301];
    char buf[8];
    int rc;

    /* Strings: at most precision characters, need not be terminated */
    CHECK_FMT("ab", "%.2s", "abcdef");
    CHECK_FMT("abc", "%.*s", 3, unterminated);
    CHECK_FMT("abc", "%.5s", "abc");
    CHECK_FMT("", "%.0s", "abc");
    CHECK_FMT("", "%.s", "abc");
    CHECK_FMT("   ab|ab   |", "%5.2s|%-5.2s|", "abc", "abc");
    /* Negative precision is taken as if it was not specified */
    CHECK_FMT("abcdef", "%.*s", -1, "abcdef");
    /* Arguments after precision are taken correctly */
    CHECK_FMT("ab-7", "%.*s-%d", 2, "abc", 7);

    /* Precision is limited to 255 */
    memset(long_str, 'a', sizeof(long_str) - 1);
    long_str[sizeof(long_str) - 1] = '\0';
    rc = snprintf(buf, sizeof(buf), "%.255s", long_str);
    TEST_ASSERT(rc == 255);
    rc = snprintf(buf, sizeof(buf), "%.300s", long_str);
    TEST_ASSERT(rc == 255);
    rc = snprintf(buf, sizeof(buf), "%.*s", 300, long_str);
    TEST_ASSERT(rc == 255);

    /* Integers: minimum number of digits */
    CHECK_FMT("00042", "%.5d", 42);
    CHECK_FMT("-00042", "%.5d", -42);
    CHECK_FMT("  00042", "%7.5d", 42);
    CHECK_FMT("00042  |", "%-7.5d|", 42);
    /* Zero padding flag is ignored with precision */
    CHECK_FMT("  00042", "%07.5d", 42);
    CHECK_FMT("12345", "%.3d", 12345);
    CHECK_FMT("0042", "%.*u", 4, 42U);
    CHECK_FMT("0x001f", "%#.4x", 31);
    /* No digits for 0 with precision 0 */
    CHECK_FMT("", "%.0d", 0);
    CHECK_FMT("   ", "%3.0d", 0);

#if MYNEWT_VAL(FLOAT_USER)
    /* Floats: number of decimal digits */
    CHECK_FMT("1.50", "%.2f", 1.5);
    CHECK_FMT("-0.2", "%.1f", -0.25);
    CHECK_FMT("2.5", "%.*f", 1, 2.5);
    CHECK_FMT("  3.12", "%6.2f", 3.125);
    CHECK_FMT("3", "%.0f", 3.25);
    CHECK_FMT("1.500000", "%.6f", 1.5);
#endif
}

TEST_CASE_SELF(printf_ptr_test)
{
    char buf[32];
    char exp[32];
    int rc;

    rc = snprintf(buf, sizeof(buf), "%p", (void *)0x1234);
    TEST_ASSERT(rc == 2 + 2 * (int)sizeof(void *));
    TEST_ASSERT(strncmp(buf, "0x", 2) == 0);
    memset(exp, '0', sizeof(exp));
    strcpy(exp + 2 * sizeof(void *) - 4 + 2, "1234");
    TEST_ASSERT(strcmp(buf + 2, exp + 2) == 0);
}

TEST_CASE_SELF(printf_trunc_test)
{
    char buf[8];
    int rc;

    /* Output is truncated and terminated, return value is not */
    memset(buf, 0x5a, sizeof(buf));
    rc = snprintf(buf, 4, "%s", "abcdef");
    TEST_ASSERT(rc == 6);
    TEST_ASSERT(strcmp(buf, "abc") == 0);
    TEST_ASSERT(buf[4] == 0x5a);

    /* Size 0 writes nothing */
    memset(buf, 0x5a, sizeof(buf));
    rc = snprintf(buf, 0, "%d", 12345);
    TEST_ASSERT(rc == 5);
    TEST_ASSERT(buf[0] == 0x5a);

    /* sprintf has no limit */
    rc = sprintf(buf, "%d-%s", 7, "xy");
    TEST_ASSERT(rc == 4);
    TEST_ASSERT(strcmp(buf, "7-xy") == 0);
}

TEST_CASE_SELF(asprintf_test)
{
    char *s = NULL;
    int rc;

    rc = asprintf(&s, "%s=%d", "val", 10);
    TEST_ASSERT_FATAL(s != NULL);
    TEST_ASSERT(rc == 6);
    TEST_ASSERT(strcmp(s, "val=10") == 0);
    free(s);
}

TEST_CASE_SELF(printf_float_test)
{
#if MYNEWT_VAL(FLOAT_USER)
    CHECK_FMT("1.500", "%f", 1.5);
    CHECK_FMT("-0.250", "%f", -0.25);
    CHECK_FMT("  3.125", "%7f", 3.125);
    CHECK_FMT("x10.000y", "x%fy", 10.0);
#endif
}
