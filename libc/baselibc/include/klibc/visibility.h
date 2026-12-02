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
 * Feature test macro handling for baselibc headers.
 *
 * The rules follow newlib's <sys/features.h> so that code that builds with
 * baselibc also builds with newlib (nano) or picolibc:
 * - without __STRICT_ANSI__ (e.g. -std=gnu11 or C++) everything is visible,
 * - in strict ISO mode (e.g. -std=c11) only ISO C declarations are visible
 *   unless the source defines _POSIX_C_SOURCE, _XOPEN_SOURCE,
 *   _DEFAULT_SOURCE, _BSD_SOURCE or _GNU_SOURCE before the first include.
 *
 * Unlike newlib this header never defines or changes user feature test
 * macros, it only derives private __BASELIBC_*_VISIBLE values.
 */

#ifndef _KLIBC_VISIBILITY_H
#define _KLIBC_VISIBILITY_H

#if defined(_GNU_SOURCE)
#define __BASELIBC_GNU_VISIBLE 1
#else
#define __BASELIBC_GNU_VISIBLE 0
#endif

/* BSD, SVID and other traditional extensions (newlib __MISC_VISIBLE) */
#if defined(_GNU_SOURCE) || defined(_DEFAULT_SOURCE) || \
    defined(_BSD_SOURCE) || defined(_SVID_SOURCE) || \
    (!defined(__STRICT_ANSI__) && !defined(_ANSI_SOURCE) && \
     !defined(_ISOC99_SOURCE) && !defined(_POSIX_SOURCE) && \
     !defined(_POSIX_C_SOURCE) && !defined(_XOPEN_SOURCE))
#define __BASELIBC_MISC_VISIBLE 1
#else
#define __BASELIBC_MISC_VISIBLE 0
#endif

#if __BASELIBC_MISC_VISIBLE
#define __BASELIBC_POSIX_VISIBLE 200809
#elif defined(_POSIX_C_SOURCE) && (_POSIX_C_SOURCE - 0) >= 200809L
#define __BASELIBC_POSIX_VISIBLE 200809
#elif defined(_POSIX_C_SOURCE) && (_POSIX_C_SOURCE - 0) >= 200112L
#define __BASELIBC_POSIX_VISIBLE 200112
#elif defined(_XOPEN_SOURCE) && (_XOPEN_SOURCE - 0) >= 700
#define __BASELIBC_POSIX_VISIBLE 200809
#elif defined(_XOPEN_SOURCE) && (_XOPEN_SOURCE - 0) >= 600
#define __BASELIBC_POSIX_VISIBLE 200112
#elif defined(_POSIX_C_SOURCE) || defined(_POSIX_SOURCE) || \
    defined(_XOPEN_SOURCE)
#define __BASELIBC_POSIX_VISIBLE 199009
#else
#define __BASELIBC_POSIX_VISIBLE 0
#endif

#if defined(_GNU_SOURCE)
#define __BASELIBC_XSI_VISIBLE 700
#elif defined(_XOPEN_SOURCE) && (_XOPEN_SOURCE - 0) >= 500
#define __BASELIBC_XSI_VISIBLE (_XOPEN_SOURCE - 0)
#elif defined(_XOPEN_SOURCE)
#define __BASELIBC_XSI_VISIBLE 4
#else
#define __BASELIBC_XSI_VISIBLE 0
#endif

#endif /* _KLIBC_VISIBILITY_H */
