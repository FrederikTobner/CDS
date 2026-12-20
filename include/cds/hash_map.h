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
 * @file hash_map.h
 * @brief Generator macros for hash maps (open addressing with linear probing)
 *
 * The macros are used like the table generators of CHIP-8: the type and the prototypes go into a header, the functions
 * are generated in exactly one .c file.
 *
 * @code
 * // header
 * CDS_HASH_MAP_TYPE(address_table, char const *, uint16_t)
 * CDS_HASH_MAP_PROTOTYPES(address_table, char const *, uint16_t)
 *
 * // one .c file
 * CDS_HASH_MAP_FUNCTIONS(address_table, char const *, uint16_t,
 *                        cds_cstr_hash, cds_cstr_eq, cds_cstr_clone, cds_cstr_drop, CDS_NO_DROP)
 * @endcode
 *
 * A container that is private to one .c file does not need a header: CDS_HASH_MAP_STATIC(NAME, K, V, ...) generates the
 * type and static functions in one place.
 *
 * Every hook is a required parameter, so none of them can be forgotten (ready-made hooks are in cds/hooks.h):
 *
 * - `size_t HASH(K const * key)`: hash of a key (the map mixes the bits of every hash)
 * - `bool EQ(K const * a, K const * b)`: equality of two keys
 * - `bool KEY_CLONE(K const * source, K * destination)`: stores a key in the map, false if that fails. CDS_COPY keeps
 *   the key as it is
 * - `void KEY_DROP(K * key)`: releases the key of a removed entry. CDS_NO_DROP does nothing
 * - `void VAL_DROP(V * value)`: releases the value of a removed entry. For a nested container its drop function
 *
 * The generated types are NAME_entry {key, value} and NAME {data, size, capacity, ...}, the name that is passed in
 * is used as it is (no suffix is added), it is also the prefix of the functions. A zero initialised map
 * (`NAME map = {0};`) is a valid empty map and needs no init call, new values start zero initialised (so a zero
 * initialised container is a valid empty value). All functions that can run out of memory report that and leave the map
 * unchanged.
 */

#ifndef CDS_HASH_MAP_H
#define CDS_HASH_MAP_H

#include "cds/common.h"

/// Defines the types NAME_entry (with the members `key` and `value`) and NAME
/// @param NAME The name of the type, it is also the prefix of the functions
/// @param K The type of the keys
/// @param V The type of the values
#define CDS_HASH_MAP_TYPE(NAME, K, V) \
    typedef struct NAME##_entry {     \
        K key;                        \
        V value;                      \
    } NAME##_entry;                   \
    typedef struct NAME {             \
        cds_hdr hdr;                  \
        NAME##_entry * data;          \
        unsigned char * state;        \
        size_t size;                  \
        size_t used;                  \
        size_t capacity;              \
    } NAME;

/**
 * Declares the functions of the map
 *
 * Every function that can run out of memory reports that and leaves the map unchanged.
 *
 * - `V * NAME_find(NAME const * map, K key)`: Searches the value of the key. @n
 *   Returns a pointer to the value, NULL if the key is not in the map.
 * - `V * NAME_get_or_insert(NAME * map, K key)`: Searches the value of the key and adds an entry with a zero
 *   initialised value if there is none. The map stores the key with the KEY_CLONE hook. @n
 *   Returns a pointer to the value, NULL if the memory for the entry could not be allocated (or KEY_CLONE failed).
 * - `cds_status_t NAME_insert(NAME * map, K key, V value)`: Adds an entry. @n
 *   Returns CDS_STATUS_INSERTED, the value now belongs to the map. CDS_STATUS_EXISTING if the key is already in the
 *   map, nothing was changed and the value stays with the caller. CDS_STATUS_ERROR if the memory could not be
 *   allocated.
 * - `bool NAME_remove(NAME * map, K key)`: Removes the entry and drops its key and value. @n
 *   Returns true if the key was in the map.
 * - `bool NAME_reserve(NAME * map, size_t entries)`: Makes room for the entries, so adding them does not allocate. @n
 *   Returns false if the memory could not be allocated.
 * - `void NAME_clear(NAME * map)`: Drops all keys and values but keeps the memory.
 * - `void NAME_drop(NAME * map)`: Drops all keys and values and frees the memory. The map is empty afterwards and can
 *   be used again.
 *
 * @param NAME The name that was passed to CDS_HASH_MAP_TYPE
 * @param K The type of the keys
 * @param V The type of the values
 */
#define CDS_HASH_MAP_PROTOTYPES(NAME, K, V)                 \
    V * NAME##_find(NAME const * map, K key);               \
    V * NAME##_get_or_insert(NAME * map, K key);            \
    cds_status_t NAME##_insert(NAME * map, K key, V value); \
    bool NAME##_remove(NAME * map, K key);                  \
    bool NAME##_reserve(NAME * map, size_t entries);        \
    void NAME##_clear(NAME * map);                          \
    void NAME##_drop(NAME * map);

/// Implementation of CDS_HASH_MAP_FUNCTIONS and CDS_HASH_MAP_STATIC, LINKAGE is the linkage of the functions
#define CDS_HASH_MAP_DEFINE_(LINKAGE, NAME, K, V, HASH, EQ, KEY_CLONE, KEY_DROP, VAL_DROP)                         \
    static void NAME##_drop_entries_(NAME * map) {                                                                 \
        for (size_t i = 0; i < map->capacity; i++) {                                                               \
            if (map->state[i] == CDS_SLOT_FULL) {                                                                  \
                KEY_DROP(&map->data[i].key);                                                                       \
                VAL_DROP(&map->data[i].value);                                                                     \
            }                                                                                                      \
        }                                                                                                          \
    }                                                                                                              \
    LINKAGE void NAME##_clear(NAME * map) {                                                                        \
        NAME##_drop_entries_(map);                                                                                 \
        if (map->capacity) {                                                                                       \
            memset(map->state, CDS_SLOT_EMPTY, map->capacity);                                                     \
        }                                                                                                          \
        map->size = map->used = 0;                                                                                 \
    }                                                                                                              \
    LINKAGE void NAME##_drop(NAME * map) {                                                                         \
        NAME##_drop_entries_(map);                                                                                 \
        if (map->state) {                                                                                          \
            CDS_FREE(map->state);                                                                                  \
        }                                                                                                          \
        if (map->data) {                                                                                           \
            CDS_FREE(map->data);                                                                                   \
        }                                                                                                          \
        map->state = NULL;                                                                                         \
        map->data = NULL;                                                                                          \
        map->size = map->used = map->capacity = 0;                                                                 \
    }                                                                                                              \
    static void NAME##_drop_erased_(void * map) {                                                                  \
        NAME##_drop((NAME *)map);                                                                                  \
    }                                                                                                              \
    static void * NAME##_next_(void const * self, void * current) {                                                \
        NAME const * map = (NAME const *)self;                                                                     \
        size_t i = current ? (size_t)((NAME##_entry *)current - map->data) + 1 : 0;                                \
        while (i < map->capacity && map->state[i] != CDS_SLOT_FULL) {                                              \
            i++;                                                                                                   \
        }                                                                                                          \
        return i < map->capacity ? (void *)&map->data[i] : NULL;                                                   \
    }                                                                                                              \
    static size_t NAME##_slot_(NAME const * map, K const * key) {                                                  \
        if (!map->capacity) {                                                                                      \
            return CDS_NOT_FOUND;                                                                                  \
        }                                                                                                          \
        size_t mask = map->capacity - 1;                                                                           \
        size_t i = cds_hash_mix(HASH(key)) & mask;                                                                 \
        /* The load factor guarantees that there is always an empty slot, so this ends */                          \
        while (map->state[i] != CDS_SLOT_EMPTY) {                                                                  \
            if (map->state[i] == CDS_SLOT_FULL && EQ(&map->data[i].key, key)) {                                    \
                return i;                                                                                          \
            }                                                                                                      \
            i = (i + 1) & mask;                                                                                    \
        }                                                                                                          \
        return CDS_NOT_FOUND;                                                                                      \
    }                                                                                                              \
    /* Moves the entries into a table of the given capacity (a power of two), which also removes the tombstones */ \
    static bool NAME##_rehash_(NAME * map, size_t capacity) {                                                      \
        unsigned char * state = (unsigned char *)cds_calloc_(capacity, 1);                                         \
        NAME##_entry * data = (NAME##_entry *)cds_alloc_array_(capacity, sizeof(NAME##_entry));                    \
        if (!state || !data) {                                                                                     \
            if (state) {                                                                                           \
                CDS_FREE(state);                                                                                   \
            }                                                                                                      \
            if (data) {                                                                                            \
                CDS_FREE(data);                                                                                    \
            }                                                                                                      \
            return false;                                                                                          \
        }                                                                                                          \
        for (size_t i = 0; i < map->capacity; i++) {                                                               \
            if (map->state[i] != CDS_SLOT_FULL) {                                                                  \
                continue;                                                                                          \
            }                                                                                                      \
            size_t j = cds_hash_mix(HASH(&map->data[i].key)) & (capacity - 1);                                     \
            while (state[j] != CDS_SLOT_EMPTY) {                                                                   \
                j = (j + 1) & (capacity - 1);                                                                      \
            }                                                                                                      \
            state[j] = CDS_SLOT_FULL;                                                                              \
            data[j] = map->data[i];                                                                                \
        }                                                                                                          \
        if (map->state) {                                                                                          \
            CDS_FREE(map->state);                                                                                  \
        }                                                                                                          \
        if (map->data) {                                                                                           \
            CDS_FREE(map->data);                                                                                   \
        }                                                                                                          \
        map->state = state;                                                                                        \
        map->data = data;                                                                                          \
        map->capacity = capacity;                                                                                  \
        map->used = map->size;                                                                                     \
        map->hdr.drop = NAME##_drop_erased_;                                                                       \
        map->hdr.next = NAME##_next_;                                                                              \
        return true;                                                                                               \
    }                                                                                                              \
    LINKAGE bool NAME##_reserve(NAME * map, size_t entries) {                                                      \
        if (entries == 0) {                                                                                        \
            return true;                                                                                           \
        }                                                                                                          \
        /* The smallest power of two that holds the entries below the load factor of 3/4 */                        \
        size_t capacity = 8;                                                                                       \
        while (capacity - capacity / 4 < entries) {                                                                \
            if (capacity > SIZE_MAX / 2) {                                                                         \
                return false;                                                                                      \
            }                                                                                                      \
            capacity *= 2;                                                                                         \
        }                                                                                                          \
        return capacity <= map->capacity || NAME##_rehash_(map, capacity);                                         \
    }                                                                                                              \
    LINKAGE V * NAME##_find(NAME const * map, K key) {                                                             \
        size_t slot = NAME##_slot_(map, &key);                                                                     \
        return slot == CDS_NOT_FOUND ? NULL : &map->data[slot].value;                                              \
    }                                                                                                              \
    LINKAGE V * NAME##_get_or_insert(NAME * map, K key) {                                                          \
        size_t slot = NAME##_slot_(map, &key);                                                                     \
        if (slot != CDS_NOT_FOUND) {                                                                               \
            return &map->data[slot].value;                                                                         \
        }                                                                                                          \
        if (!map->capacity || map->used + 1 > map->capacity - map->capacity / 4) {                                 \
            /* Only a map that really is full grows, if tombstones fill it up they are cleaned up instead */       \
            size_t capacity =                                                                                      \
                !map->capacity ? 8 : ((map->size + 1) * 2 > map->capacity ? map->capacity * 2 : map->capacity);    \
            if (!NAME##_rehash_(map, capacity)) {                                                                  \
                return NULL;                                                                                       \
            }                                                                                                      \
        }                                                                                                          \
        size_t mask = map->capacity - 1;                                                                           \
        slot = cds_hash_mix(HASH(&key)) & mask;                                                                    \
        while (map->state[slot] == CDS_SLOT_FULL) {                                                                \
            slot = (slot + 1) & mask;                                                                              \
        }                                                                                                          \
        NAME##_entry * entry = &map->data[slot];                                                                   \
        memset(entry, 0, sizeof(NAME##_entry));                                                                    \
        if (!KEY_CLONE(&key, &entry->key)) {                                                                       \
            return NULL;                                                                                           \
        }                                                                                                          \
        if (map->state[slot] == CDS_SLOT_EMPTY) {                                                                  \
            map->used++;                                                                                           \
        }                                                                                                          \
        map->state[slot] = CDS_SLOT_FULL;                                                                          \
        map->size++;                                                                                               \
        return &entry->value;                                                                                      \
    }                                                                                                              \
    LINKAGE cds_status_t NAME##_insert(NAME * map, K key, V value) {                                               \
        if (NAME##_slot_(map, &key) != CDS_NOT_FOUND) {                                                            \
            return CDS_STATUS_EXISTING; /* key and value stay with the caller */                                   \
        }                                                                                                          \
        V * slot = NAME##_get_or_insert(map, key);                                                                 \
        if (!slot) {                                                                                               \
            return CDS_STATUS_ERROR;                                                                               \
        }                                                                                                          \
        *slot = value;                                                                                             \
        return CDS_STATUS_INSERTED;                                                                                \
    }                                                                                                              \
    LINKAGE bool NAME##_remove(NAME * map, K key) {                                                                \
        size_t slot = NAME##_slot_(map, &key);                                                                     \
        if (slot == CDS_NOT_FOUND) {                                                                               \
            return false;                                                                                          \
        }                                                                                                          \
        KEY_DROP(&map->data[slot].key);                                                                            \
        VAL_DROP(&map->data[slot].value);                                                                          \
        map->state[slot] = CDS_SLOT_DELETED;                                                                       \
        map->size--;                                                                                               \
        return true;                                                                                               \
    }

/// Defines the functions (external linkage), expand it in exactly one .c file
/// @param NAME The name that was passed to CDS_HASH_MAP_TYPE
/// @param K The type of the keys
/// @param V The type of the values
/// @param HASH Hook `size_t HASH(K const * key)` that hashes a key
/// @param EQ Hook `bool EQ(K const * a, K const * b)` that compares two keys
/// @param KEY_CLONE Hook `bool KEY_CLONE(K const * source, K * destination)` that stores a key in the map, it returns
/// false if that fails. CDS_COPY keeps the key as it is
/// @param KEY_DROP Hook `void KEY_DROP(K * key)` that releases a key, CDS_NO_DROP if it owns nothing
/// @param VAL_DROP Hook `void VAL_DROP(V * value)` that releases a value, CDS_NO_DROP if it owns nothing
#define CDS_HASH_MAP_FUNCTIONS(NAME, K, V, HASH, EQ, KEY_CLONE, KEY_DROP, VAL_DROP) \
    CDS_HASH_MAP_DEFINE_(, NAME, K, V, HASH, EQ, KEY_CLONE, KEY_DROP, VAL_DROP)

/// Defines the type and the functions (internal linkage) in one place, for a map that is private to one .c file
/// @param NAME The name of the type, it is also the prefix of the functions
/// @param K The type of the keys
/// @param V The type of the values
/// @param HASH Hook `size_t HASH(K const * key)` that hashes a key
/// @param EQ Hook `bool EQ(K const * a, K const * b)` that compares two keys
/// @param KEY_CLONE Hook `bool KEY_CLONE(K const * source, K * destination)` that stores a key in the map, it returns
/// false if that fails. CDS_COPY keeps the key as it is
/// @param KEY_DROP Hook `void KEY_DROP(K * key)` that releases a key, CDS_NO_DROP if it owns nothing
/// @param VAL_DROP Hook `void VAL_DROP(V * value)` that releases a value, CDS_NO_DROP if it owns nothing
#define CDS_HASH_MAP_STATIC(NAME, K, V, HASH, EQ, KEY_CLONE, KEY_DROP, VAL_DROP) \
    CDS_HASH_MAP_TYPE(NAME, K, V)                                                \
    CDS_HASH_MAP_DEFINE_(CDS_MAYBE_UNUSED static inline, NAME, K, V, HASH, EQ, KEY_CLONE, KEY_DROP, VAL_DROP)

#endif
