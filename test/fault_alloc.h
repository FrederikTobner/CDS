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

/* Allocator for the tests: counts the live allocations (a leak is a test failure), can be told to fail, and notices if
 * the containers pass NULL to the free hook (they promise not to) */
#ifndef CDS_TEST_FAULT_ALLOC_H
#define CDS_TEST_FAULT_ALLOC_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

void * cds_test_malloc(size_t size);
void * cds_test_calloc(size_t count, size_t size);
void * cds_test_realloc(void * pointer, size_t size);
void cds_test_free(void * pointer);
/// Copy of a string from the test allocator
char * cds_test_strdup(char const * string);

/// Lifts the failure limit and resets the call counters, the number of live allocations is kept
void cds_test_alloc_reset(void);
/// Forgets everything including the live allocations (start of a test)
void cds_test_alloc_forget(void);
/// Lets `successes` more allocation calls succeed, every one after that fails (returns NULL)
void cds_test_alloc_fail_after(size_t successes);
/// Number of allocation calls (malloc, calloc and realloc) since the last reset
size_t cds_test_alloc_calls(void);
size_t cds_test_calloc_calls(void);
size_t cds_test_realloc_calls(void);
/// Number of allocations that were not freed yet
size_t cds_test_alloc_live(void);
/// Number of times the free hook was called with NULL
size_t cds_test_free_null_calls(void);

#ifdef __cplusplus
}
#endif

#endif
