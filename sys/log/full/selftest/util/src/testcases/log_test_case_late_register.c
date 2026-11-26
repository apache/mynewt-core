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

#include "log_test_util/log_test_util.h"

/* Registered by log_init() from log_registrations link table */
LOG_REGISTER_CBMEM(ltclr_static_log, "static_cbmem", 256, LOG_LEVEL_DEBUG);

static int ltclr_static_log_entries;

static void
ltclr_append_cb(struct log *log, uint32_t idx)
{
    (void)idx;

    if (log == &ltclr_static_log) {
        ltclr_static_log_entries++;
    }
}

TEST_CASE_SELF(log_test_case_late_register)
{
    int rc;
    struct fcb_log fcb_log1;
    struct log log1 = { 0 };
    struct fcb_log fcb_log2;
    struct log log2 = { 0 };

    /* Static log was registered during sysinit */
    TEST_ASSERT_FATAL(log_find("static_cbmem") == &ltclr_static_log);

    ltu_setup_2fcbs(&fcb_log1, &log1, &fcb_log2, &log2);

    log_set_append_cb(&ltclr_static_log, ltclr_append_cb);
    ltclr_static_log_entries = 0;

    /* Persist something */
    rc = log_append_body(&log1, 0, LOG_LEVEL_INFO, LOG_ETYPE_STRING, "0", 1);
    TEST_ASSERT(rc == 0);
    rc = log_append_body(&log2, 0, LOG_LEVEL_INFO, LOG_ETYPE_STRING, "1", 1);
    TEST_ASSERT(rc == 0);

    /* Registering storage log after first write must not assert */
    rc = log_register("log2", &log2, &log_fcb_handler, &fcb_log2, LOG_SYSLEVEL);
    TEST_ASSERT(rc == 0);

#if MYNEWT_VAL(LOG_GLOBAL_IDX) && MYNEWT_VAL(LOG_LEVEL) <= LOG_LEVEL_WARN
    /* Other logs are informed about late registration */
    TEST_ASSERT(ltclr_static_log_entries == 1);
#else
    TEST_ASSERT(ltclr_static_log_entries == 0);
#endif
}
