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

#include "os/mynewt.h"
#include "log_test_util/log_test_util.h"

TEST_SUITE(log_test_suite_cbmem_flat)
{
    log_test_case_cbmem_append();
    log_test_case_cbmem_append_body();
    log_test_case_cbmem_printf();
}

TEST_SUITE(log_test_suite_cbmem_mbuf)
{
    log_test_case_cbmem_append_mbuf();
    log_test_case_cbmem_append_mbuf_body();
}

TEST_SUITE(log_test_suite_fcb_flat)
{
    log_test_case_fcb_append();
    log_test_case_fcb_append_body();
    log_test_case_fcb_printf();
}

TEST_SUITE(log_test_suite_fcb_mbuf)
{
    log_test_case_fcb_append_mbuf();
    log_test_case_fcb_append_mbuf_body();
}

TEST_SUITE(log_test_suite_misc)
{
    log_test_case_level();
    log_test_case_append_cb();
    log_test_case_read_past_end();
#if MYNEWT_VAL(LOG_FCB)
    log_test_case_2logs();
    log_test_case_late_register();
#endif
}
