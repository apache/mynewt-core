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

#include <stdlib.h>
#include <strntoimax.h>
#include "testutil/testutil.h"

TEST_CASE_SELF(atoi_test)
{
    TEST_ASSERT(atoi("0") == 0);
    TEST_ASSERT(atoi("123") == 123);
    TEST_ASSERT(atoi("  -42xyz") == -42);
    TEST_ASSERT(atoi("+7") == 7);
    /* atoi is always base 10 */
    TEST_ASSERT(atoi("0x10") == 0);
    TEST_ASSERT(atoi("010") == 10);
    TEST_ASSERT(atoi("abc") == 0);

    TEST_ASSERT(atol("-2147483648") == -2147483647L - 1);
    TEST_ASSERT(atoll("-9223372036854775807") == -9223372036854775807LL);
}

TEST_CASE_SELF(strtol_test)
{
    const char *s;
    char *end;

    s = " \t\n-123abc";
    TEST_ASSERT(strtol(s, &end, 10) == -123);
    TEST_ASSERT(end == s + 7);

    s = "0x1fZ";
    TEST_ASSERT(strtol(s, &end, 16) == 0x1f);
    TEST_ASSERT(end == s + 4);
    TEST_ASSERT(strtol(s, &end, 0) == 0x1f);
    TEST_ASSERT(end == s + 4);

    s = "0777";
    /* Octal 777 */
    TEST_ASSERT(strtol(s, &end, 0) == 511);
    TEST_ASSERT(end == s + 4);
    TEST_ASSERT(strtol(s, &end, 10) == 777);

    s = "1012";
    TEST_ASSERT(strtol(s, &end, 2) == 5);
    TEST_ASSERT(end == s + 3);

    s = "zZ";
    TEST_ASSERT(strtol(s, &end, 36) == 35 * 36 + 35);
    TEST_ASSERT(end == s + 2);

    s = "+0";
    TEST_ASSERT(strtol(s, &end, 10) == 0);
    TEST_ASSERT(end == s + 2);

    /* NULL endptr is allowed */
    TEST_ASSERT(strtol("55", NULL, 10) == 55);
}

TEST_CASE_SELF(strtoul_test)
{
    char *end;

    TEST_ASSERT(strtoul("4294967295", &end, 10) == 4294967295UL);
    TEST_ASSERT(*end == '\0');
    TEST_ASSERT(strtoul("ffffffff", NULL, 16) == 0xffffffffUL);
    /* Negation is done in the unsigned type */
    TEST_ASSERT(strtoul("-1", NULL, 10) == (unsigned long)-1);

    TEST_ASSERT(strtoll("-9223372036854775807", NULL, 10) ==
                -9223372036854775807LL);
    TEST_ASSERT(strtoull("18446744073709551615", NULL, 10) ==
                18446744073709551615ULL);
    TEST_ASSERT(strtoull("0XFFFFFFFFFFFFFFFF", NULL, 0) ==
                18446744073709551615ULL);
}

TEST_CASE_SELF(strntoimax_test)
{
    char *end;
    const char *s = "12345";

    /* Only first n characters are parsed */
    TEST_ASSERT(strntoimax(s, &end, 10, 3) == 123);
    TEST_ASSERT(end == s + 3);
    TEST_ASSERT(strntoumax("-0x10", &end, 16, 5) == (uintmax_t)-16);
    TEST_ASSERT(strntoimax("-0x10", &end, 0, 5) == -16);
    TEST_ASSERT(strntoimax("99", &end, 10, 0) == 0);
}

TEST_CASE_SELF(strtof_test)
{
    const char *s;
    char *end;
    float f;

    s = "1.5x";
    f = strtof(s, &end);
    TEST_ASSERT(f == 1.5f);
    TEST_ASSERT(end == s + 3);

    f = strtof("  -0.25", &end);
    TEST_ASSERT(f == -0.25f);
    TEST_ASSERT(*end == '\0');

    f = strtof("125e-2", NULL);
    TEST_ASSERT(f > 1.2499f && f < 1.2501f);

    f = strtof("1.5E3", NULL);
    TEST_ASSERT(f == 1500.0f);

    f = strtof("0.001", NULL);
    TEST_ASSERT(f > 0.000999f && f < 0.001001f);

    TEST_ASSERT(strtof("0", NULL) == 0.0f);
}
