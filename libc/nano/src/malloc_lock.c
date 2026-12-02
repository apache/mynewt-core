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

#include <os/mynewt.h>

#if MYNEWT_VAL(LIBC_THREAD_SAFE_HEAP_ALLOCATION)

#include <malloc.h>

void nano_malloc_lock_init(void);

/*
 * newlib calls __malloc_lock()/__malloc_unlock() around heap operations.
 * Calls can nest (e.g. realloc() calling malloc()), os_mutex handles that.
 * Before the OS is started os_mutex_pend() returns without locking, which
 * is fine as there is only one context then.
 */
static struct os_mutex heap_mutex;

void
__malloc_lock(struct _reent *r)
{
    os_mutex_pend(&heap_mutex, OS_TIMEOUT_NEVER);
}

void
__malloc_unlock(struct _reent *r)
{
    os_mutex_release(&heap_mutex);
}

void
nano_malloc_lock_init(void)
{
    os_mutex_init(&heap_mutex);
}

#endif
