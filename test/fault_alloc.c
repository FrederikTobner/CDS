/****************************************************************************
 * Copyright (C) 2026 by Frederik Tobner                                    *
 *                                                                          *
 * This file is part of CDS.                                                *
 *                                                                          *
 * Permission to use, copy, modify, and distribute this software and its    *
 * documentation under the terms of the GNU General Public License is       *
 * hereby granted.                                                          *
 * No representations are made about the suitability of this software for   *
 * any purpose.                                                             *
 * It is provided "as is" without express or implied warranty.              *
 * See the <https://www.gnu.org/licenses/gpl-3.0.html/>GNU General Public   *
 * License for more details.                                                *
 ****************************************************************************/

#include "fault_alloc.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

static size_t limit = SIZE_MAX;
static size_t calls = 0;
static size_t calloc_calls = 0;
static size_t realloc_calls = 0;
static size_t live = 0;
static size_t free_null_calls = 0;

/* Every allocation call counts, the ones behind the limit fail */
static int allowed(void) {
    calls++;
    return calls <= limit;
}

void * cds_test_malloc(size_t size) {
    void * pointer = allowed() ? malloc(size) : NULL;
    if (pointer) {
        live++;
    }
    return pointer;
}

void * cds_test_calloc(size_t count, size_t size) {
    calloc_calls++;
    void * pointer = allowed() ? calloc(count, size) : NULL;
    if (pointer) {
        live++;
    }
    return pointer;
}

void * cds_test_realloc(void * pointer, size_t size) {
    realloc_calls++;
    if (!allowed()) {
        return NULL; /* like the real realloc: the old block stays valid */
    }
    void * result = realloc(pointer, size);
    if (result && !pointer) {
        live++;
    }
    return result;
}

void cds_test_free(void * pointer) {
    if (!pointer) {
        free_null_calls++;
        return;
    }
    live--;
    free(pointer);
}

char * cds_test_strdup(char const * string) {
    size_t size = strlen(string) + 1;
    char * copy = (char *)cds_test_malloc(size);
    if (copy) {
        memcpy(copy, string, size);
    }
    return copy;
}

void cds_test_alloc_reset(void) {
    limit = SIZE_MAX;
    calls = 0;
    calloc_calls = 0;
    realloc_calls = 0;
}

void cds_test_alloc_forget(void) {
    cds_test_alloc_reset();
    live = 0;
    free_null_calls = 0;
}

void cds_test_alloc_fail_after(size_t successes) {
    calls = 0;
    calloc_calls = 0;
    realloc_calls = 0;
    limit = successes;
}

size_t cds_test_alloc_calls(void) {
    return calls;
}

size_t cds_test_calloc_calls(void) {
    return calloc_calls;
}

size_t cds_test_realloc_calls(void) {
    return realloc_calls;
}

size_t cds_test_alloc_live(void) {
    return live;
}

size_t cds_test_free_null_calls(void) {
    return free_null_calls;
}
