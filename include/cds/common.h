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
 * @brief Definitions shared by all CDS containers: allocator configuration, status codes, CDS_FOREACH and CDS_DROP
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

/// Internal: returned by the slot search of the hash map when it finds nothing
/// The value can't be a valid index, because a container can't hold SIZE_MAX elements
#define CDS_NOT_FOUND_ SIZE_MAX

/// Result of an operation that may add an entry to a container
/// Only CDS_STATUS_ERROR is negative, so `status < 0` checks for an error (like the -1 of POSIX functions)
typedef enum {
    CDS_STATUS_ERROR = -1,   ///< Out of memory (or a failing key clone), the container is unchanged
    CDS_STATUS_EXISTING = 0, ///< An entry for the key is already present, nothing was added or consumed
    CDS_STATUS_INSERTED = 1  ///< A new entry was created, key and value now belong to the container
} cds_status_t;

/// States of the slots of the open addressing table of a hash map
enum {
    CDS_SLOT_EMPTY_ = 0,  ///< Never used, ends a probe sequence
    CDS_SLOT_FULL_ = 1,   ///< Holds an entry
    CDS_SLOT_DELETED_ = 2 ///< Held an entry that was removed (a tombstone), a probe sequence continues over it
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
/// what lets CDS_FOREACH and CDS_DROP work on every container without knowing its type, and lets containers nest.
typedef struct cds_hdr_t {
    /// Releases everything the container owns, NULL as long as the container never allocated
    void (*drop)(void * self);
    /// NULL as current gives the first element, NULL is the end
    void * (*next)(void const * self, void * current);
} cds_hdr_t;

/// Steps to the next element of a container (the implementation of CDS_FOREACH)
/// @param header The header of the container
/// @param self The container
/// @param current The element that was visited last, NULL to start with the first one
/// @return The element after current, NULL if there is none (or the container never allocated)
static inline void * cds_next_(cds_hdr_t const * header, void const * self, void * current) {
    return header->next ? header->next(self, current) : NULL;
}

/// Releases everything the container owns. The container is empty afterwards and can be used again
/// Works with every container, a zero initialised container that never allocated is fine as well
/// @param container Pointer to the container
#define CDS_DROP(container)                     \
    do {                                        \
        if ((container)->hdr.drop) {            \
            (container)->hdr.drop((container)); \
        }                                       \
    } while (0)

/// CDS_FOREACH needs typeof (C23, or the GNU extension of GCC and Clang). Everything else of CDS works with C99
#if defined(__STDC_VERSION__) && __STDC_VERSION__ >= 202311L
#define CDS_TYPEOF(expression) typeof(expression)
#elif defined(__GNUC__) || defined(__clang__)
#define CDS_TYPEOF(expression) __typeof__(expression)
#elif defined(_MSC_VER) && _MSC_VER >= 1939
#define CDS_TYPEOF(expression) typeof(expression)
#endif

#ifdef CDS_TYPEOF
/// Iterates over any container: `it` points to an element of a dynamic array, and to an entry of a hash map.
/// Break works, the container must not be changed (apart from the elements) while it is iterated.
/// @param it Name of the pointer that is declared for the loop
/// @param container Pointer to the container
#define CDS_FOREACH(it, container)                                                                    \
    for (CDS_TYPEOF((container)->data[0]) * it = cds_next_(&(container)->hdr, (container), NULL); it; \
         it = cds_next_(&(container)->hdr, (container), it))
#endif // CDS_TYPEOF

/// Hook parameter of the generator macros for elements, keys and values that own nothing
/// @param pointer Pointer to the element that is dropped (ignored)
#define CDS_NO_DROP(pointer)          ((void)(pointer))

/// Hook parameter of the generator macros for keys that are stored as they are (a shallow copy)
/// What the key owns is handed over to the container, so it has to be allocated with the allocator of CDS
/// @param source Pointer to the key that is stored
/// @param destination Pointer to the key in the container
/// @return Always true, copying can't fail
#define CDS_COPY(source, destination) (*(destination) = *(source), true)

/// Mixes the bits of a hash value (the finalizer of MurmurHash3)
/// The hash map then applies it to every hash
/// @param hash The hash value where the bits are mixed
/// @return The mixed bits of the hash value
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
/// @param count The amount of types to allocate
/// @param size The size of the type in byte
/// @return A pointer to the allocated memory or NULL if something went wrong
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
/// @param count The amount of elements to allocate
/// @param element_size The size of an individual element in byte
/// @return A void pointer to the allocated memory
static inline void * cds_alloc_array_(size_t count, size_t element_size) {
    return (SIZE_MAX / element_size >= count) ? CDS_MALLOC(count * element_size) : NULL;
}

/// Changes the size of a memory block, NULL if that fails (the block is untouched then)
/// @param pointer A pointer to the old block
/// @param old_size The size in bytes of the old block
/// @param new_size The new size of the memory block after resizing
/// @return A void pointer to the resized memory block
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
/// @param data Pointer to Pointer of the old data structure where the capacity is set
/// @param capacity Pointer to the amount of memory that the data structure will be set to
/// @param element_size The size of an individual element in the data structure
/// @param new_capacity The new capacity (amount of elements) in the data structure
/// @return true if the new capacity was set, false if it failed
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
/// @param data Pointer to pointer to the data where the capacity should be doubled
/// @param capacity The current capacity of the data structure (amount of elements it can store)
/// @param element_size The size each element occupies in memeory individually
/// @param wanted The desired capacity (amount of elements that can be stored)
/// @return true if the container has grown successfully, false if not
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
