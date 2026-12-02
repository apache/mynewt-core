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

#ifndef _STRINGS_H
#define _STRINGS_H

#include <klibc/extern.h>
#include <klibc/visibility.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

__extern int strcasecmp(const char *, const char *);
__extern int strncasecmp(const char *, const char *, size_t);

#if __BASELIBC_MISC_VISIBLE || __BASELIBC_POSIX_VISIBLE <= 200112
__extern void bzero(void *, size_t);
__extern char *index(const char *, int);
__extern char *rindex(const char *, int);
#endif

#ifdef __cplusplus
}
#endif

#endif /* _STRINGS_H */
