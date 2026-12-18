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

/*
 * lwIP httpd custom files (fs_open_custom() and others) taken from
 * lwip_httpd_files link table.  Entry is kept in fs_file pextension, its
 * own handle state (lwip_httpd_fh arg) in fs_file state.
 */

#include <stdint.h>
#include <string.h>

#include <os/mynewt.h>

#if MYNEWT_VAL(LWIP_APPS_HTTPD) && MYNEWT_VAL(LWIP_APPS_HTTPD_FILES)

#include <lwip/apps/fs.h>
#include <lwip_apps/httpd_files.h>

static void
lwip_httpd_fh_get(const struct fs_file *file, struct lwip_httpd_fh *fh)
{
    fh->data = file->data;
    fh->len = file->len;
    fh->index = file->index;
    fh->arg = file->state;
}

static int
lwip_httpd_file_open(const struct lwip_httpd_file *e, struct fs_file *file,
                     const char *uri)
{
    struct lwip_httpd_fh fh = { 0 };

    if (e->open == NULL) {
        fh.data = e->data;
        fh.len = e->len;
        file->flags = LWIP_HTTPD_FILE_FLAGS_CONST;
    } else if (!e->open(&fh, uri)) {
        return 0;
    } else if (fh.len < 0 || (fh.data == NULL && e->read == NULL)) {
        /* Would fail httpd assertions */
        if (e->close != NULL) {
            e->close(&fh);
        }
        return 0;
    } else {
        file->flags = 0;
    }

    file->data = fh.data;
    file->len = fh.len;
    /* In memory file is sent at once, other is read from index 0 */
    file->index = fh.data != NULL ? fh.len : 0;
    file->flags |= FS_FILE_FLAGS_HEADER_PERSISTENT;
    file->pextension = (fs_file_extension *)(uintptr_t)e;
    file->state = fh.arg;

    return 1;
}

/* Length of directory entry path that is prefix of uri, otherwise 0 */
static size_t
lwip_httpd_dir_match(const struct lwip_httpd_file *e, const char *uri)
{
    size_t len = strlen(e->path);

    if (len == 0 || e->path[len - 1] != '/' || strncmp(e->path, uri, len) != 0) {
        return 0;
    }

    return len;
}

int
fs_open_custom(struct fs_file *file, const char *name)
{
    size_t limit = SIZE_MAX;
    size_t best;
    size_t len;

    LINK_TABLE_FOREACH(e, lwip_httpd_files) {
        if (strcmp(e->path, name) == 0 && lwip_httpd_file_open(e, file, name)) {
            return 1;
        }
    }

    /* Directories, longest first */
    for (;;) {
        best = 0;
        LINK_TABLE_FOREACH(e, lwip_httpd_files) {
            len = lwip_httpd_dir_match(e, name);
            if (len < limit && len > best) {
                best = len;
            }
        }
        if (best == 0) {
            return 0;
        }
        LINK_TABLE_FOREACH(e, lwip_httpd_files) {
            if (lwip_httpd_dir_match(e, name) == best &&
                lwip_httpd_file_open(e, file, name)) {
                return 1;
            }
        }
        limit = best;
    }
}

int
fs_read_custom(struct fs_file *file, char *buffer, int count)
{
    const struct lwip_httpd_file *e = file->pextension;
    struct lwip_httpd_fh fh;
    int len;

    if (count > file->len - file->index) {
        count = file->len - file->index;
    }
    lwip_httpd_fh_get(file, &fh);
    len = e->read(&fh, buffer, count);
    file->state = fh.arg;
    if (len <= 0 || len > count) {
        return FS_READ_EOF;
    }
    file->index += len;

    return len;
}

void
fs_close_custom(struct fs_file *file)
{
    const struct lwip_httpd_file *e = file->pextension;
    struct lwip_httpd_fh fh;

    if (e->close != NULL) {
        lwip_httpd_fh_get(file, &fh);
        e->close(&fh);
    }
}

/* LWIP_HTTPD_FILE_STATE hooks, only custom files use state */
void *
fs_state_init(struct fs_file *file, const char *name)
{
    return NULL;
}

void
fs_state_free(struct fs_file *file, void *state)
{
}

#endif
