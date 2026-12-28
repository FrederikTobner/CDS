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
 * @file hooks.h
 * @brief Ready-made hooks for the generator macros. Nothing here is applied implicitly, a hook is used by naming it
 */

#ifndef CDS_HOOKS_H
#define CDS_HOOKS_H

#include "cds/common.h"

/// 32 bit FNV-1a of a block of memory
/// @param data Pointer to the data where the hash calculated
/// @param size The size of the data the pointer points to in byte
/// @return The calculated hash value
static inline size_t cds_fnv1a(void const * data, size_t size) {
    uint32_t hash = UINT32_C(0x811c9dc5);
    unsigned char const * bytes = (unsigned char const *)data;
    for (size_t i = 0; i < size; i++) {
        hash ^= bytes[i];
        hash *= UINT32_C(0x01000193);
    }
    return hash;
}

/// Hash of a key that is a single number or pointer, compared by value. A key of another type does not compile
/// @param key Pointer to the key
/// @return The value of the key as hash
#define CDS_HASH_VALUE(key) ((size_t)(uintptr_t)(*(key)))

/// Equality of keys that are a single number or pointer, compared by value. A key of another type does not compile
/// @param a Pointer to the first key
/// @param b Pointer to the second key
/// @return true if the keys are equal
#define CDS_EQ_VALUE(a, b)  (*(a) == *(b))

/// Hash of a key by its bytes. Only correct for keys without padding, floating point members and pointers to content:
/// the bytes have to describe the value completely
/// @param key Pointer to the key
/// @return The hash of the bytes of the key
#define CDS_HASH_BYTES(key) cds_fnv1a((key), sizeof *(key))

/// Equality of keys by their bytes, with the same restrictions as CDS_HASH_BYTES
/// @param a Pointer to the first key
/// @param b Pointer to the second key
/// @return true if all bytes of the keys are equal
#define CDS_EQ_BYTES(a, b)  (memcmp((a), (b), sizeof *(a)) == 0)

/// Hash of a NUL terminated string (char const *), the string is hashed by its content
/// @param key Pointer to the string
/// @return The hash of the string
static inline size_t cds_cstr_hash(char const * const * key) {
    return cds_fnv1a(*key, strlen(*key));
}

/// Equality of two NUL terminated strings (char const *), they are compared by content
/// @param a Pointer to the first string
/// @param b Pointer to the second string
/// @return true if the strings have the same content
static inline bool cds_cstr_eq(char const * const * a, char const * const * b) {
    return strcmp(*a, *b) == 0;
}

/// Copies the string with CDS_MALLOC, false if that fails. The copy belongs to the container, cds_cstr_drop releases it
/// @param source The char pointer that is cloned
/// @param destination Pointer to a char pointer where the copy will be stored
/// @return true on success, false on failure
static inline bool cds_cstr_clone(char const * const * source, char const ** destination) {
    size_t size = strlen(*source) + 1;
    char * copy = (char *)CDS_MALLOC(size);
    if (!copy) {
        return false;
    }
    memcpy(copy, *source, size);
    *destination = copy;
    return true;
}

/// Releases a string that is owned by a container (it has to come from CDS_MALLOC) and clears the pointer
/// @param string Pointer to the char pointer that is dropped
static inline void cds_cstr_drop(char const ** string) {
    /* The string was allocated by the container (or handed over to it), so it is fine to release it. The union avoids a
     * cast that drops const */
    union {
        char const * constant;
        char * mutable_string;
    } owned;
    owned.constant = *string;
    CDS_FREE(owned.mutable_string);
    *string = NULL;
}

/// Value type of a set: a hash map that only has keys. It is not used for anything
typedef struct {
    char unused;
} cds_unit_t;

#endif
