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

/**
 * @file common.h
 * @brief Definitions shared by all CDS containers: allocator configuration, status codes, generic foreach and drop
 *
 * The allocator can be replaced by defining the hooks before the first CDS header is included (in the .c file that
 * expands the FUNCTIONS macros, that is the only place where the containers allocate):
 *
 * @code
 * #define CDS_MALLOC(size)  my_malloc(size)   // required, together with CDS_FREE
 * #define CDS_FREE(pointer) my_free(pointer)  // required, never called with NULL
 * #define CDS_CALLOC(count, size) ...         // optional, malloc and memset are used if it is not defined
 * #define CDS_REALLOC(pointer, size) ...      // optional, malloc, memcpy and free are used if it is not defined
 * @endcode
 *
 * Without any of the hooks malloc, calloc, realloc and free are used.
 */

#ifndef CDS_COMMON_H
#define CDS_COMMON_H

#include <assert.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#if defined(CDS_MALLOC) != defined(CDS_FREE)
#error "CDS_MALLOC and CDS_FREE have to be defined together"
#endif
#if !defined(CDS_MALLOC) && (defined(CDS_CALLOC) || defined(CDS_REALLOC))
#error "CDS_CALLOC and CDS_REALLOC can only be defined together with CDS_MALLOC and CDS_FREE"
#endif
#ifndef CDS_MALLOC
#define CDS_MALLOC(size)           malloc(size)
#define CDS_FREE(pointer)          free(pointer)
#define CDS_CALLOC(count, size)    calloc(count, size)
#define CDS_REALLOC(pointer, size) realloc(pointer, size)
#endif

/// Returned by searches that find nothing
#define CDS_NOT_FOUND SIZE_MAX

/// Result of an operation that may add an entry to a container
typedef enum {
    CDS_STATUS_ERROR = -1,   ///< Out of memory (or a failing key clone), the container is unchanged
    CDS_STATUS_EXISTING = 0, ///< An entry for the key is already present, nothing was added or consumed
    CDS_STATUS_INSERTED = 1  ///< A new entry was created, key and value now belong to the container
} cds_status_t;

/// States of the slots of the open addressing table of a hash map
enum {
    CDS_SLOT_EMPTY = 0,
    CDS_SLOT_FULL = 1,
    CDS_SLOT_DELETED = 2
};

/// Marks the functions of a static instantiation as possibly unused (a .c file does not have to use every operation)
#if defined(__STDC_VERSION__) && __STDC_VERSION__ >= 202000L && defined(__has_c_attribute)
#if __has_c_attribute(maybe_unused)
#define CDS_MAYBE_UNUSED [[maybe_unused]]
#endif
#endif
#ifndef CDS_MAYBE_UNUSED
#if defined(__GNUC__) || defined(__clang__)
#define CDS_MAYBE_UNUSED __attribute__((unused))
#else
#define CDS_MAYBE_UNUSED
#endif
#endif

/// First member of every container. The generated functions fill it in when the container first allocates, which is
/// what lets foreach and cds_drop work on every container without knowing its type, and lets containers nest.
typedef struct cds_hdr {
    void (*drop)(void * self);
    void * (*next)(void const * self, void * current); ///< NULL as current gives the first element, NULL is the end
} cds_hdr;

static inline void * cds_next_(cds_hdr const * header, void const * self, void * current) {
    return header->next ? header->next(self, current) : NULL;
}

/// Releases everything the container owns. The container is empty afterwards and can be used again
#define cds_drop(container)                     \
    do {                                        \
        if ((container)->hdr.drop) {            \
            (container)->hdr.drop((container)); \
        }                                       \
    } while (0)

/// foreach needs typeof (C23, or the GNU extension of GCC and Clang). Everything else of CDS works with C99
#if defined(__STDC_VERSION__) && __STDC_VERSION__ >= 202311L
#define CDS_TYPEOF(expression) typeof(expression)
#elif defined(__GNUC__) || defined(__clang__)
#define CDS_TYPEOF(expression) __typeof__(expression)
#elif defined(_MSC_VER) && _MSC_VER >= 1939
#define CDS_TYPEOF(expression) typeof(expression)
#endif

#ifdef CDS_TYPEOF
/// Iterates over any container: `it` points to an element of a dynamic array, and to an entry of a hash map. Break
/// works, the container must not be changed (apart from the elements) while it is iterated.
#define foreach(it, container)                                                                        \
    for (CDS_TYPEOF((container)->data[0]) * it = cds_next_(&(container)->hdr, (container), NULL); it; \
         it = cds_next_(&(container)->hdr, (container), it))
#endif

/// Hook parameter of the generator macros for elements that own nothing
#define CDS_NO_DROP(pointer)          ((void)(pointer))
/// Hook parameter of the generator macros for keys that are stored as they are (a shallow copy)
#define CDS_COPY(source, destination) (*(destination) = *(source), true)

/// Mixes the bits of a hash value (the finalizer of MurmurHash3), the hash map applies it to every hash
static inline size_t cds_hash_mix(size_t hash) {
    uint64_t h = (uint64_t)hash;
    h ^= h >> 33;
    h *= UINT64_C(0xff51afd7ed558ccd);
    h ^= h >> 33;
    h *= UINT64_C(0xc4ceb9fe1a85ec53);
    h ^= h >> 33;
    return (size_t)h;
}

/// Allocates zeroed memory, NULL if that fails or the size overflows
static inline void * cds_calloc_(size_t count, size_t size) {
#ifdef CDS_CALLOC
    return CDS_CALLOC(count, size);
#else
    if (size != 0 && count > SIZE_MAX / size) {
        return NULL;
    }
    void * memory = CDS_MALLOC(count * size);
    if (memory) {
        memset(memory, 0, count * size);
    }
    return memory;
#endif
}

/// Allocates memory for an array, NULL if that fails or the size overflows
static inline void * cds_alloc_array_(size_t count, size_t element_size) {
    return (SIZE_MAX / element_size >= count) ? CDS_MALLOC(count * element_size) : NULL;
}

/// Changes the size of a memory block, NULL if that fails (the block is untouched then)
static inline void * cds_resize_(void * pointer, size_t old_size, size_t new_size) {
#ifdef CDS_REALLOC
    (void)old_size;
    return CDS_REALLOC(pointer, new_size);
#else
    void * resized = CDS_MALLOC(new_size);
    if (!resized) {
        return NULL;
    }
    if (pointer) {
        memcpy(resized, pointer, old_size < new_size ? old_size : new_size);
        CDS_FREE(pointer);
    }
    return resized;
#endif
}

/// Sets the capacity of an array storage, false if that fails or the size overflows (the storage is untouched then)
static inline bool cds_set_capacity_(void ** data, size_t * capacity, size_t element_size, size_t new_capacity) {
    if (new_capacity == 0) {
        if (*data) {
            CDS_FREE(*data);
        }
        *data = NULL;
        *capacity = 0;
        return true;
    }
    if (SIZE_MAX / element_size < new_capacity) {
        return false;
    }
    void * resized = cds_resize_(*data, *capacity * element_size, new_capacity * element_size);
    if (!resized) {
        return false;
    }
    *data = resized;
    *capacity = new_capacity;
    return true;
}

/// Makes room for at least `wanted` elements, the capacity doubles (it starts with 4)
static inline bool cds_grow_(void ** data, size_t * capacity, size_t element_size, size_t wanted) {
    if (wanted <= *capacity) {
        return true;
    }
    size_t next = *capacity ? *capacity : 4;
    while (next < wanted) {
        if (next > SIZE_MAX / 2) {
            return false;
        }
        next *= 2;
    }
    return cds_set_capacity_(data, capacity, element_size, next);
}

#endif
