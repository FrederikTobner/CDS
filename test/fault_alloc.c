#include "fault_alloc.h"

#include <stdint.h>
#include <stdlib.h>

static size_t limit = SIZE_MAX;
static size_t calls = 0;
static size_t live = 0;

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
    void * pointer = allowed() ? calloc(count, size) : NULL;
    if (pointer) {
        live++;
    }
    return pointer;
}

void * cds_test_realloc(void * pointer, size_t size) {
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
    if (pointer) {
        live--;
    }
    free(pointer);
}

void cds_test_alloc_reset(void) {
    limit = SIZE_MAX;
    calls = 0;
}

void cds_test_alloc_forget(void) {
    cds_test_alloc_reset();
    live = 0;
}

void cds_test_alloc_fail_after(size_t successes) {
    calls = 0;
    limit = successes;
}

size_t cds_test_alloc_calls(void) {
    return calls;
}

size_t cds_test_alloc_live(void) {
    return live;
}
