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

#ifndef H_LWIP_APPS_HTTPD_FILES_
#define H_LWIP_APPS_HTTPD_FILES_

/*
 * Files served by lwIP httpd (LWIP_APPS_HTTPD_FILES), registered by any
 * package in lwip_httpd_files link table.
 *
 * File is looked up by URI path without query: first entry with equal
 * path, then entries whose path ends with '/' (directory) and is prefix
 * of URI, longest first.  Entry whose open returns 0 is skipped and next
 * one is tried.  Content-Type comes from file name extension.
 *
 * open fills struct lwip_httpd_fh:
 * - data, len: file in memory, e.g. generated into allocated buffer that
 *   close frees.  Data is copied to TCP, so it may be freed in close.
 * - data NULL, len: file of len bytes is read in parts by read into
 *   buffer of httpd, e.g. from file system.  read returns number of
 *   bytes copied to buf (at most count), 0 or negative on error.  index
 *   (bytes read so far) is advanced by caller.
 * - arg is free for the entry, e.g. open file of fs/fs.
 *
 * len must be known in open, it is sent as Content-Length.
 * All functions are called from tcpip thread with lwIP core locked, they
 * must not block for long.
 *
 * This header does not include lwIP fs.h, its struct fs_file and fs_open()
 * clash with fs/fs.
 */

#include <os/link_tables.h>

struct lwip_httpd_fh {
    const char *data;
    int len;
    int index;
    void *arg;
};

struct lwip_httpd_file {
    /* "/name.ext" or directory "/dir/" */
    const char *path;
    /* Returns 1 when file is opened, 0 to try other entries */
    int (*open)(struct lwip_httpd_fh *fh, const char *uri);
    /* Only for files with data NULL */
    int (*read)(struct lwip_httpd_fh *fh, char *buf, int count);
    /* Optional */
    void (*close)(struct lwip_httpd_fh *fh);
    /* Constant data of LWIP_HTTPD_STATIC_FILE(), open is NULL */
    const char *data;
    int len;
};

LINK_TABLE(struct lwip_httpd_file, lwip_httpd_files);

#define LWIP_HTTPD_FILE(name_, path_, open_, read_, close_)                   \
    LWIP_HTTPD_FILE_ELEMENT(name_) = {                                        \
        .path = path_,                                                        \
        .open = open_,                                                        \
        .read = read_,                                                        \
        .close = close_,                                                      \
    }

/* File with constant data_ of len_ bytes, e.g. sizeof(str) - 1 */
#define LWIP_HTTPD_STATIC_FILE(name_, path_, data_, len_)                     \
    LWIP_HTTPD_FILE_ELEMENT(name_) = {                                        \
        .path = path_,                                                        \
        .data = data_,                                                        \
        .len = len_,                                                          \
    }

#define LWIP_HTTPD_FILE_ELEMENT(name_)                                        \
    LINK_TABLE_ELEMENT(lwip_httpd_files, lwip_httpd_file_##name_)

#endif
