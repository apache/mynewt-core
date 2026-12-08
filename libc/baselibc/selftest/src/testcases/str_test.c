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
#include <string.h>
#include <strings.h>
#include "testutil/testutil.h"

TEST_CASE_SELF(strlen_test)
{
    TEST_ASSERT(strlen("") == 0);
    TEST_ASSERT(strlen("a") == 1);
    TEST_ASSERT(strlen("abc\0def") == 3);

    TEST_ASSERT(strnlen("abc", 10) == 3);
    TEST_ASSERT(strnlen("abc", 3) == 3);
    TEST_ASSERT(strnlen("abc", 2) == 2);
    TEST_ASSERT(strnlen("abc", 0) == 0);
}

TEST_CASE_SELF(strcpy_test)
{
    char buf[8];

    memset(buf, 'x', sizeof(buf));
    TEST_ASSERT(strcpy(buf, "abc") == buf);
    TEST_ASSERT(memcmp(buf, "abc\0x", 5) == 0);

    /* strncpy pads with NUL up to n */
    memset(buf, 'x', sizeof(buf));
    TEST_ASSERT(strncpy(buf, "ab", 5) == buf);
    TEST_ASSERT(memcmp(buf, "ab\0\0\0x", 6) == 0);

    /* strncpy does not terminate when src is longer than n */
    memset(buf, 'x', sizeof(buf));
    strncpy(buf, "abcdef", 3);
    TEST_ASSERT(memcmp(buf, "abcx", 4) == 0);
}

TEST_CASE_SELF(strlcpy_test)
{
    char buf[8];

    memset(buf, 'x', sizeof(buf));
    TEST_ASSERT(strlcpy(buf, "abc", sizeof(buf)) == 3);
    TEST_ASSERT(strcmp(buf, "abc") == 0);

    /* Truncation returns length of src and always terminates */
    TEST_ASSERT(strlcpy(buf, "abcdefghij", 4) == 10);
    TEST_ASSERT(strcmp(buf, "abc") == 0);

    /* Zero size writes nothing */
    memset(buf, 'x', sizeof(buf));
    TEST_ASSERT(strlcpy(buf, "abc", 0) == 3);
    TEST_ASSERT(buf[0] == 'x');

    strcpy(buf, "ab");
    TEST_ASSERT(strlcat(buf, "cd", sizeof(buf)) == 4);
    TEST_ASSERT(strcmp(buf, "abcd") == 0);
    TEST_ASSERT(strlcat(buf, "efghij", sizeof(buf)) == 10);
    TEST_ASSERT(strcmp(buf, "abcdefg") == 0);
    /* dst not terminated within size: return size + strlen(src) */
    TEST_ASSERT(strlcat(buf, "xy", 3) == 5);
    TEST_ASSERT(strcmp(buf, "abcdefg") == 0);
}

TEST_CASE_SELF(strcat_test)
{
    char buf[16];

    strcpy(buf, "ab");
    TEST_ASSERT(strcat(buf, "cd") == buf);
    TEST_ASSERT(strcmp(buf, "abcd") == 0);
    TEST_ASSERT(strcat(buf, "") == buf);
    TEST_ASSERT(strcmp(buf, "abcd") == 0);

    /* strncat appends at most n characters and always terminates */
    TEST_ASSERT(strncat(buf, "efgh", 2) == buf);
    TEST_ASSERT(strcmp(buf, "abcdef") == 0);
    TEST_ASSERT(strncat(buf, "g", 5) == buf);
    TEST_ASSERT(strcmp(buf, "abcdefg") == 0);
}

TEST_CASE_SELF(strcmp_test)
{
    TEST_ASSERT(strcmp("abc", "abc") == 0);
    TEST_ASSERT(strcmp("abc", "abd") < 0);
    TEST_ASSERT(strcmp("abd", "abc") > 0);
    TEST_ASSERT(strcmp("ab", "abc") < 0);
    TEST_ASSERT(strcmp("abc", "ab") > 0);
    TEST_ASSERT(strcmp("", "") == 0);
    /* Characters compare as unsigned char */
    TEST_ASSERT(strcmp("\x80", "\x01") > 0);

    TEST_ASSERT(strncmp("abcx", "abcy", 3) == 0);
    TEST_ASSERT(strncmp("abcx", "abcy", 4) < 0);
    TEST_ASSERT(strncmp("ab", "abc", 3) < 0);
    TEST_ASSERT(strncmp("a", "b", 0) == 0);
    TEST_ASSERT(strncmp("\x80", "\x01", 1) > 0);
}

TEST_CASE_SELF(strcasecmp_test)
{
    TEST_ASSERT(strcasecmp("Hello", "hELLO") == 0);
    TEST_ASSERT(strcasecmp("abc", "ABD") < 0);
    TEST_ASSERT(strcasecmp("ABD", "abc") > 0);
    TEST_ASSERT(strcasecmp("ab", "ABC") < 0);
    TEST_ASSERT(strcasecmp("", "") == 0);

    TEST_ASSERT(strncasecmp("HeLLo world", "hello WORLD", 11) == 0);
    TEST_ASSERT(strncasecmp("abcX", "ABCy", 3) == 0);
    TEST_ASSERT(strncasecmp("abcX", "ABCy", 4) < 0);
    TEST_ASSERT(strncasecmp("a", "b", 0) == 0);
}

TEST_CASE_SELF(strchr_test)
{
    const char *s = "abcabc";

    TEST_ASSERT(strchr(s, 'b') == s + 1);
    TEST_ASSERT(strchr(s, 'd') == NULL);
    /* Terminating NUL is part of the string */
    TEST_ASSERT(strchr(s, '\0') == s + 6);

    TEST_ASSERT(strrchr(s, 'b') == s + 4);
    TEST_ASSERT(strrchr(s, 'd') == NULL);
    TEST_ASSERT(strrchr(s, '\0') == s + 6);
    TEST_ASSERT(strrchr("", 'a') == NULL);
}

TEST_CASE_SELF(strstr_test)
{
    const char *s = "aababcabcd";

    TEST_ASSERT(strstr(s, "abc") == s + 3);
    TEST_ASSERT(strstr(s, "abcd") == s + 6);
    TEST_ASSERT(strstr(s, "abcde") == NULL);
    TEST_ASSERT(strstr(s, "") == s);
    TEST_ASSERT(strstr("", "a") == NULL);
    TEST_ASSERT(strstr("", "") != NULL);
}

TEST_CASE_SELF(strspn_test)
{
    TEST_ASSERT(strspn("abcde", "abc") == 3);
    TEST_ASSERT(strspn("abcde", "") == 0);
    TEST_ASSERT(strspn("", "abc") == 0);
    TEST_ASSERT(strspn("aaa", "a") == 3);

    TEST_ASSERT(strcspn("abcde", "dc") == 2);
    TEST_ASSERT(strcspn("abcde", "xyz") == 5);
    TEST_ASSERT(strcspn("abcde", "") == 5);
    TEST_ASSERT(strcspn("", "abc") == 0);

    TEST_ASSERT(strcmp(strpbrk("abcde", "ed"), "de") == 0);
    TEST_ASSERT(strpbrk("abcde", "xyz") == NULL);
    TEST_ASSERT(strpbrk("abcde", "") == NULL);
}

TEST_CASE_SELF(strtok_test)
{
    char buf[32];
    char *save;
    char *t;

    strcpy(buf, ",,ab,,c d,");
    TEST_ASSERT_FATAL((t = strtok(buf, ", ")) != NULL);
    TEST_ASSERT(strcmp(t, "ab") == 0);
    TEST_ASSERT_FATAL((t = strtok(NULL, ", ")) != NULL);
    TEST_ASSERT(strcmp(t, "c") == 0);
    TEST_ASSERT_FATAL((t = strtok(NULL, ", ")) != NULL);
    TEST_ASSERT(strcmp(t, "d") == 0);
    TEST_ASSERT(strtok(NULL, ", ") == NULL);

    strcpy(buf, ",,,");
    TEST_ASSERT(strtok(buf, ",") == NULL);

    strcpy(buf, "a=1;b=2");
    TEST_ASSERT_FATAL((t = strtok_r(buf, ";", &save)) != NULL);
    TEST_ASSERT(strcmp(t, "a=1") == 0);
    TEST_ASSERT_FATAL((t = strtok_r(NULL, ";", &save)) != NULL);
    TEST_ASSERT(strcmp(t, "b=2") == 0);
    TEST_ASSERT(strtok_r(NULL, ";", &save) == NULL);
}

TEST_CASE_SELF(strsep_test)
{
    char buf[16];
    char *p;

    strcpy(buf, "a,,b");
    p = buf;
    TEST_ASSERT(strcmp(strsep(&p, ","), "a") == 0);
    /* Empty field between two delimiters */
    TEST_ASSERT(strcmp(strsep(&p, ","), "") == 0);
    TEST_ASSERT(strcmp(strsep(&p, ","), "b") == 0);
    TEST_ASSERT(p == NULL);
    TEST_ASSERT(strsep(&p, ",") == NULL);
}

TEST_CASE_SELF(strdup_test)
{
    char *s;

    s = strdup("abc");
    TEST_ASSERT_FATAL(s != NULL);
    TEST_ASSERT(strcmp(s, "abc") == 0);
    free(s);

    s = strdup("");
    TEST_ASSERT_FATAL(s != NULL);
    TEST_ASSERT(s[0] == '\0');
    free(s);
}

TEST_CASE_SELF(strerror_test)
{
    /* baselibc has no error strings, just check for a valid string */
    TEST_ASSERT(strerror(0) != NULL);
}
