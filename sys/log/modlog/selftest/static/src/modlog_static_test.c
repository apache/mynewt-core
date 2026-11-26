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
#include "testutil/testutil.h"
#include "modlog/modlog.h"

#define MLST_MODULE 42

/* Log and mapping are registered by log_init() and modlog_init() */
LOG_REGISTER_CBMEM(mlst_log, "mlst", 256, LOG_LEVEL_DEBUG);
MODLOG_REGISTER(mlst_mapping, MLST_MODULE, &mlst_log, LOG_LEVEL_INFO);

struct mlst_foreach_arg {
    struct modlog_desc descs[4];
    int num_descs;
};

static int mlst_appended;

static int
mlst_foreach_fn(const struct modlog_desc *desc, void *arg)
{
    struct mlst_foreach_arg *mfa = arg;

    TEST_ASSERT_FATAL(mfa->num_descs < ARRAY_SIZE(mfa->descs));
    mfa->descs[mfa->num_descs++] = *desc;

    return 0;
}

static void
mlst_append_cb(struct log *log, uint32_t idx)
{
    (void)idx;

    if (log == &mlst_log) {
        mlst_appended++;
    }
}

TEST_CASE_SELF(modlog_static_test_case_mapping)
{
    struct mlst_foreach_arg mfa = { 0 };
    int rc;

    /* Only mapping from link table exists */
    rc = modlog_foreach(mlst_foreach_fn, &mfa);
    TEST_ASSERT_FATAL(rc == 0);
    TEST_ASSERT_FATAL(mfa.num_descs == 1);
    TEST_ASSERT(mfa.descs[0].module == MLST_MODULE);
    TEST_ASSERT(mfa.descs[0].log == &mlst_log);
    TEST_ASSERT(mfa.descs[0].min_level == LOG_LEVEL_INFO);

    /* Writes to module reach statically registered log */
    log_set_append_cb(&mlst_log, mlst_append_cb);
    mlst_appended = 0;

    modlog_printf(MLST_MODULE, LOG_LEVEL_INFO, "info\n");
    TEST_ASSERT(mlst_appended == 1);

    /* Writes below mapping level are discarded */
    modlog_printf(MLST_MODULE, LOG_LEVEL_DEBUG, "debug\n");
    TEST_ASSERT(mlst_appended == 1);
}

TEST_SUITE(modlog_static_test_suite)
{
    modlog_static_test_case_mapping();
}

int
main(int argc, char **argv)
{
    modlog_static_test_suite();

    return tu_any_failed;
}
