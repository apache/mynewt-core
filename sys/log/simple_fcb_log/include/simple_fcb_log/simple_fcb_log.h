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

#ifndef H_SIMPLE_FCB_LOG_
#define H_SIMPLE_FCB_LOG_

#include <os/mynewt.h>
#include <log/log.h>

#ifdef __cplusplus
extern "C" {
#endif

#if MYNEWT_VAL(LOG_FCB)
struct simple_fcb_log {
    struct log log;
    struct fcb_log fcb_log;
    /** Number of sectors in sectors array */
    uint32_t sector_count;
    /** Sectors used by FCB */
    struct flash_area *sectors;
};

#elif MYNEWT_VAL(LOG_FCB2)

struct simple_fcb_log {
    struct log log;
    struct fcb_log fcb_log;
    struct flash_sector_range sectors;
};

#endif

/**
 * Initialize and add simple FCB or FCB2 based log
 *
 * @param simplelog - simple log to initialize and register
 * @param flash_area_id - flash area to be used for storage
 * @param log_name - log name
 * @param fcb_magic - value that is stored in every sector to allow verification that
 *                    sector belongs to fcb log
 * @return 0 on success, non-zero on failure
 */
int simple_fcb_log_register(struct simple_fcb_log *simplelog, int flash_area_id,
                            const char *log_name, uint32_t fcb_magic);

/**
 * Define simple FCB or FCB2 log that is registered by log_init().
 *
 * Whole flash area is used by the log.
 * i.e.
 * LOG_REGISTER_FCB(app_log, "app", FLASH_AREA_APP_LOG, 0x31474F4C,
 *                  LOG_SYSLEVEL);
 * Log for log functions is accessible as &app_log.log.
 *
 * @param var - name of struct simple_fcb_log variable that is defined by
 *              this macro
 * @param name - log name
 * @param flash_area_id - flash area used for log storage
 * @param fcb_magic - FCB magic number
 * @param level - log level (ignored for now)
 */
#define LOG_REGISTER_FCB(var, name, flash_area_id, fcb_magic, level)          \
    struct simple_fcb_log var;                                                \
    static int                                                                \
    var##_fcb_init(const struct log_reg_entry *entry)                         \
    {                                                                         \
        int rc;                                                               \
        rc = simple_fcb_log_register(&var, (flash_area_id), entry->name,      \
                                     (fcb_magic));                            \
        return rc;                                                            \
    }                                                                         \
    LOG_REGISTRATION_ENTRY(var##_reg_entry, &var.log, name, &log_fcb_handler, \
                           &var.fcb_log, level, var##_fcb_init)

#ifdef __cplusplus
}
#endif

#endif
