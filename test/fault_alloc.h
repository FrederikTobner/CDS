/* Allocator for the tests: counts the live allocations (a leak is a test failure) and can be told to fail */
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

/// Lifts the failure limit and resets the call counter, the number of live allocations is kept
void cds_test_alloc_reset(void);
/// Forgets everything including the live allocations (start of a test)
void cds_test_alloc_forget(void);
/// Lets `successes` more allocation calls succeed, every one after that fails (returns NULL)
void cds_test_alloc_fail_after(size_t successes);
/// Number of allocation calls (malloc, calloc and realloc) since the last reset
size_t cds_test_alloc_calls(void);
/// Number of allocations that were not freed yet
size_t cds_test_alloc_live(void);

#ifdef __cplusplus
}
#endif

#endif
