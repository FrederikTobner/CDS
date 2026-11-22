/**
 * @file common.h
 * @brief Definitions shared by all CDS templates: allocator hooks, status codes and token pasting helpers
 *
 * The allocator hooks have to be defined *before* the first CDS header is included (usually in the .c file that also
 * defines the `*_IMPLEMENTATION` macros), so that all templates of a translation unit use the same allocator:
 *
 * @code
 * #define CDS_MALLOC(size) my_malloc(size)
 * #define CDS_CALLOC(count, size) my_calloc(count, size)
 * #define CDS_REALLOC(pointer, size) my_realloc(pointer, size)
 * #define CDS_FREE(pointer) my_free(pointer)
 * @endcode
 */
#ifndef CDS_COMMON_H
#define CDS_COMMON_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#if !defined(CDS_MALLOC) && !defined(CDS_CALLOC) && !defined(CDS_REALLOC) && !defined(CDS_FREE)
#define CDS_MALLOC(size)           malloc(size)
#define CDS_CALLOC(count, size)    calloc(count, size)
#define CDS_REALLOC(pointer, size) realloc(pointer, size)
#define CDS_FREE(pointer)          free(pointer)
#elif !defined(CDS_MALLOC) || !defined(CDS_CALLOC) || !defined(CDS_REALLOC) || !defined(CDS_FREE)
#error "CDS_MALLOC, CDS_CALLOC, CDS_REALLOC and CDS_FREE have to be defined together"
#endif

/// Two levels of indirection, so that the arguments are expanded before they are pasted together
#define CDS_CAT_(a, b) a##b
#define CDS_CAT(a, b)  CDS_CAT_(a, b)

/// Returned by the search functions if nothing was found
#define CDS_NOT_FOUND  SIZE_MAX

/// Result of an operation that may add an entry to a container
typedef enum {
    CDS_STATUS_ERROR = -1,   ///< Out of memory (or a failing update), the container is unchanged
    CDS_STATUS_EXISTING = 0, ///< An entry for the key was already present
    CDS_STATUS_INSERTED = 1  ///< A new entry was created
} cds_status_t;

/// States of the slots of an open addressing table
enum {
    CDS_SLOT_EMPTY = 0,
    CDS_SLOT_FULL = 1,
    CDS_SLOT_DELETED = 2
};

#endif
