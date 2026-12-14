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
#include <assert.h>
#include <stddef.h>
#include "os/mynewt.h"
#include "testutil/testutil.h"

TEST_CASE_DECL(ctype_test)
TEST_CASE_DECL(memcpy_test)
TEST_CASE_DECL(memmove_test)
TEST_CASE_DECL(memset_test)
TEST_CASE_DECL(memcmp_test)
TEST_CASE_DECL(memchr_test)
TEST_CASE_DECL(memmem_test)
TEST_CASE_DECL(memccpy_test)
TEST_CASE_DECL(memswap_test)
TEST_CASE_DECL(bzero_test)
TEST_CASE_DECL(printf_int_test)
TEST_CASE_DECL(printf_flags_test)
TEST_CASE_DECL(printf_str_test)
TEST_CASE_DECL(printf_prec_test)
TEST_CASE_DECL(printf_ptr_test)
TEST_CASE_DECL(printf_trunc_test)
TEST_CASE_DECL(asprintf_test)
TEST_CASE_DECL(printf_float_test)
TEST_CASE_DECL(malloc_test)
TEST_CASE_DECL(calloc_test)
TEST_CASE_DECL(realloc_test)
TEST_CASE_DECL(qsort_test)
TEST_CASE_DECL(rand_test)
TEST_CASE_DECL(abs_test)
TEST_CASE_DECL(memfile_test)
TEST_CASE_DECL(strlen_test)
TEST_CASE_DECL(strcpy_test)
TEST_CASE_DECL(strlcpy_test)
TEST_CASE_DECL(strcat_test)
TEST_CASE_DECL(strcmp_test)
TEST_CASE_DECL(strcasecmp_test)
TEST_CASE_DECL(strchr_test)
TEST_CASE_DECL(strstr_test)
TEST_CASE_DECL(strspn_test)
TEST_CASE_DECL(strtok_test)
TEST_CASE_DECL(strsep_test)
TEST_CASE_DECL(strdup_test)
TEST_CASE_DECL(strerror_test)
TEST_CASE_DECL(strndup_test)
TEST_CASE_DECL(strnstr_test)
TEST_CASE_DECL(sscanf_set_test)
TEST_CASE_DECL(atoi_test)
TEST_CASE_DECL(strtol_test)
TEST_CASE_DECL(strtoul_test)
TEST_CASE_DECL(strntoimax_test)
TEST_CASE_DECL(strtof_test)
TEST_CASE_DECL(tinyprintf_test)

TEST_SUITE(baselibc_test_suite)
{
    ctype_test();
    memcpy_test();
    memmove_test();
    memset_test();
    memcmp_test();
    memchr_test();
    memmem_test();
    memccpy_test();
    memswap_test();
    bzero_test();
    printf_int_test();
    printf_flags_test();
    printf_str_test();
    printf_prec_test();
    printf_ptr_test();
    printf_trunc_test();
    asprintf_test();
    printf_float_test();
    malloc_test();
    calloc_test();
    realloc_test();
    qsort_test();
    rand_test();
    abs_test();
    memfile_test();
    strlen_test();
    strcpy_test();
    strlcpy_test();
    strcat_test();
    strcmp_test();
    strcasecmp_test();
    strchr_test();
    strstr_test();
    strspn_test();
    strtok_test();
    strsep_test();
    strdup_test();
    strerror_test();
    strndup_test();
    strnstr_test();
    sscanf_set_test();
    atoi_test();
    strtol_test();
    strtoul_test();
    strntoimax_test();
    strtof_test();
    tinyprintf_test();
}

int
main(int argc, char **argv)
{
    baselibc_test_suite();

    return tu_any_failed;
}
