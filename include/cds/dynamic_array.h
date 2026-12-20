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
 * @file dynamic_array.h
 * @brief Generator macros for dynamic arrays
 *
 * The macros are used like the table generators of CHIP-8: the type and the prototypes go into a header, the functions
 * are generated in exactly one .c file.
 *
 * @code
 * // header
 * CDS_DYNAMIC_ARRAY_TYPE(address_array, uint16_t)
 * CDS_DYNAMIC_ARRAY_PROTOTYPES(address_array, uint16_t)
 *
 * // one .c file
 * CDS_DYNAMIC_ARRAY_FUNCTIONS(address_array, uint16_t, CDS_NO_DROP)
 * @endcode
 *
 * A container that is private to one .c file does not need a header: CDS_DYNAMIC_ARRAY_STATIC(NAME, T, ELEM_DROP)
 * generates the type and static functions in one place.
 *
 * ELEM_DROP is a hook, `void ELEM_DROP(T * element)`, that is called for every element that is removed or dropped and
 * releases what the element owns (CDS_NO_DROP if it owns nothing). The hook is a required parameter, so it can't be
 * forgotten.
 *
 * The generated type is NAME {data, size, capacity}, it is named exactly like the name that is passed in (NAME_t if
 * that is the name), and so is the prefix of the functions. A zero initialised array (`NAME array = {0};`) is a valid
 * empty array and needs no init call. All functions that can run out of memory report that and leave the array
 * unchanged.
 */

#ifndef CDS_DYNAMIC_ARRAY_H
#define CDS_DYNAMIC_ARRAY_H

#include "cds/common.h"

/// Defines the type NAME, which has the members `data`, `size` and `capacity`
/// @param NAME The name of the type, it is also the prefix of the functions
/// @param T The type of the elements
#define CDS_DYNAMIC_ARRAY_TYPE(NAME, T) \
    typedef struct NAME {               \
        cds_hdr hdr;                    \
        T * data;                       \
        size_t size;                    \
        size_t capacity;                \
    } NAME;

/**
 * Declares the functions of the array
 *
 * Every function that can run out of memory reports that and leaves the array unchanged. The functions that take an
 * index assert that the index is valid.
 *
 * - `bool NAME_add(NAME * array, T value)`: Appends the value. @n
 *   Returns false if the memory for it could not be allocated.
 * - `bool NAME_insert(NAME * array, size_t index, T value)`: Inserts the value at the index (`index <= size`) and moves
 *   the following elements. @n
 *   Returns false if the memory for it could not be allocated.
 * - `void NAME_remove(NAME * array, size_t index)`: Drops the element at the index and moves the following elements, so
 *   the order is kept.
 * - `void NAME_swap_remove(NAME * array, size_t index)`: Drops the element at the index and moves the last element into
 *   the gap. It is O(1), but the order changes.
 * - `void NAME_pop(NAME * array, T * out)`: Removes the last element (the array must not be empty). It is handed over
 *   to `out`, or dropped if `out` is NULL.
 * - `bool NAME_reserve(NAME * array, size_t capacity)`: Makes room for `capacity` elements in total. @n
 *   Returns false if the memory could not be allocated.
 * - `bool NAME_shrink_to_fit(NAME * array)`: Releases the capacity that is not used. @n
 *   Returns false if the memory could not be reallocated, the array is unchanged then.
 * - `void NAME_clear(NAME * array)`: Drops the elements but keeps the memory.
 * - `void NAME_drop(NAME * array)`: Drops the elements and frees the memory. The array is empty afterwards and can be
 *   used again.
 *
 * @param NAME The name that was passed to CDS_DYNAMIC_ARRAY_TYPE
 * @param T The type of the elements
 */
#define CDS_DYNAMIC_ARRAY_PROTOTYPES(NAME, T)                \
    bool NAME##_add(NAME * array, T value);                  \
    bool NAME##_insert(NAME * array, size_t index, T value); \
    void NAME##_remove(NAME * array, size_t index);          \
    void NAME##_swap_remove(NAME * array, size_t index);     \
    void NAME##_pop(NAME * array, T * out);                  \
    bool NAME##_reserve(NAME * array, size_t capacity);      \
    bool NAME##_shrink_to_fit(NAME * array);                 \
    void NAME##_clear(NAME * array);                         \
    void NAME##_drop(NAME * array);

/// Implementation of CDS_DYNAMIC_ARRAY_FUNCTIONS and CDS_DYNAMIC_ARRAY_STATIC, LINKAGE is the linkage of the functions
#define CDS_DYNAMIC_ARRAY_DEFINE_(LINKAGE, NAME, T, ELEM_DROP)                                        \
    LINKAGE void NAME##_clear(NAME * array) {                                                         \
        for (size_t i = 0; i < array->size; i++) {                                                    \
            ELEM_DROP(&array->data[i]);                                                               \
        }                                                                                             \
        array->size = 0;                                                                              \
    }                                                                                                 \
    LINKAGE void NAME##_drop(NAME * array) {                                                          \
        NAME##_clear(array);                                                                          \
        if (array->data) {                                                                            \
            CDS_FREE(array->data);                                                                    \
        }                                                                                             \
        array->data = NULL;                                                                           \
        array->capacity = 0;                                                                          \
    }                                                                                                 \
    static void NAME##_drop_erased_(void * array) {                                                   \
        NAME##_drop((NAME *)array);                                                                   \
    }                                                                                                 \
    static void * NAME##_next_(void const * self, void * current) {                                   \
        NAME const * array = (NAME const *)self;                                                      \
        T * next = current ? (T *)current + 1 : array->data;                                          \
        return (array->data && next < array->data + array->size) ? (void *)next : NULL;               \
    }                                                                                                 \
    LINKAGE bool NAME##_reserve(NAME * array, size_t capacity) {                                      \
        void * storage = array->data;                                                                 \
        if (!cds_grow_(&storage, &array->capacity, sizeof(T), capacity)) {                            \
            return false;                                                                             \
        }                                                                                             \
        array->data = (T *)storage;                                                                   \
        array->hdr.drop = NAME##_drop_erased_;                                                        \
        array->hdr.next = NAME##_next_;                                                               \
        return true;                                                                                  \
    }                                                                                                 \
    LINKAGE bool NAME##_shrink_to_fit(NAME * array) {                                                 \
        void * storage = array->data;                                                                 \
        if (!cds_set_capacity_(&storage, &array->capacity, sizeof(T), array->size)) {                 \
            return false;                                                                             \
        }                                                                                             \
        array->data = (T *)storage;                                                                   \
        return true;                                                                                  \
    }                                                                                                 \
    LINKAGE bool NAME##_add(NAME * array, T value) {                                                  \
        if (!NAME##_reserve(array, array->size + 1)) {                                                \
            return false;                                                                             \
        }                                                                                             \
        array->data[array->size++] = value;                                                           \
        return true;                                                                                  \
    }                                                                                                 \
    LINKAGE bool NAME##_insert(NAME * array, size_t index, T value) {                                 \
        assert(index <= array->size);                                                                 \
        if (!NAME##_reserve(array, array->size + 1)) {                                                \
            return false;                                                                             \
        }                                                                                             \
        memmove(&array->data[index + 1], &array->data[index], (array->size - index) * sizeof(T));     \
        array->data[index] = value;                                                                   \
        array->size++;                                                                                \
        return true;                                                                                  \
    }                                                                                                 \
    LINKAGE void NAME##_remove(NAME * array, size_t index) {                                          \
        assert(index < array->size);                                                                  \
        ELEM_DROP(&array->data[index]);                                                               \
        memmove(&array->data[index], &array->data[index + 1], (array->size - index - 1) * sizeof(T)); \
        array->size--;                                                                                \
    }                                                                                                 \
    LINKAGE void NAME##_swap_remove(NAME * array, size_t index) {                                     \
        assert(index < array->size);                                                                  \
        ELEM_DROP(&array->data[index]);                                                               \
        array->size--;                                                                                \
        if (index != array->size) {                                                                   \
            array->data[index] = array->data[array->size];                                            \
        }                                                                                             \
    }                                                                                                 \
    LINKAGE void NAME##_pop(NAME * array, T * out) {                                                  \
        assert(array->size > 0);                                                                      \
        array->size--;                                                                                \
        if (out) {                                                                                    \
            *out = array->data[array->size];                                                          \
        } else {                                                                                      \
            ELEM_DROP(&array->data[array->size]);                                                     \
        }                                                                                             \
    }

/// Defines the functions (external linkage), expand it in exactly one .c file
/// @param NAME The name that was passed to CDS_DYNAMIC_ARRAY_TYPE
/// @param T The type of the elements
/// @param ELEM_DROP Hook `void ELEM_DROP(T * element)` that releases what an element owns, CDS_NO_DROP if it owns
/// nothing
#define CDS_DYNAMIC_ARRAY_FUNCTIONS(NAME, T, ELEM_DROP) CDS_DYNAMIC_ARRAY_DEFINE_(, NAME, T, ELEM_DROP)

/// Defines the type and the functions (internal linkage) in one place, for an array that is private to one .c file
/// @param NAME The name of the type, it is also the prefix of the functions
/// @param T The type of the elements
/// @param ELEM_DROP Hook `void ELEM_DROP(T * element)` that releases what an element owns, CDS_NO_DROP if it owns
/// nothing
#define CDS_DYNAMIC_ARRAY_STATIC(NAME, T, ELEM_DROP) \
    CDS_DYNAMIC_ARRAY_TYPE(NAME, T)                  \
    CDS_DYNAMIC_ARRAY_DEFINE_(CDS_MAYBE_UNUSED static inline, NAME, T, ELEM_DROP)

#endif
