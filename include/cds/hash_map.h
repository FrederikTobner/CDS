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
 * The generated types are NAME_entry_t {key, value} and NAME_t {data, size, capacity, ...}. A zero initialised map
 * (`NAME_t map = {0};`) is a valid empty map and needs no init call, new values start zero initialised (so a zero
 * initialised container is a valid empty value). All functions that can run out of memory report that and leave the map
 * unchanged.
 */

#ifndef CDS_HASH_MAP_H
#define CDS_HASH_MAP_H

#include "cds/common.h"

/// Defines NAME_entry_t and NAME_t
#define CDS_HASH_MAP_TYPE(NAME, K, V) \
    typedef struct NAME##_entry {     \
        K key;                        \
        V value;                      \
    } NAME##_entry_t;                 \
    typedef struct NAME {             \
        cds_hdr hdr;                  \
        NAME##_entry_t * data;        \
        unsigned char * state;        \
        size_t size;                  \
        size_t used;                  \
        size_t capacity;              \
    } NAME##_t;

/// Declares the functions of the map
#define CDS_HASH_MAP_PROTOTYPES(NAME, K, V)                     \
    V * NAME##_find(NAME##_t const * map, K key);               \
    V * NAME##_get_or_insert(NAME##_t * map, K key);            \
    cds_status_t NAME##_insert(NAME##_t * map, K key, V value); \
    bool NAME##_remove(NAME##_t * map, K key);                  \
    bool NAME##_reserve(NAME##_t * map, size_t entries);        \
    void NAME##_clear(NAME##_t * map);                          \
    void NAME##_drop(NAME##_t * map);

#define CDS_HASH_MAP_DEFINE_(LINKAGE, NAME, K, V, HASH, EQ, KEY_CLONE, KEY_DROP, VAL_DROP)                         \
    static void NAME##_drop_entries_(NAME##_t * map) {                                                             \
        for (size_t i = 0; i < map->capacity; i++) {                                                               \
            if (map->state[i] == CDS_SLOT_FULL) {                                                                  \
                KEY_DROP(&map->data[i].key);                                                                       \
                VAL_DROP(&map->data[i].value);                                                                     \
            }                                                                                                      \
        }                                                                                                          \
    }                                                                                                              \
    LINKAGE void NAME##_clear(NAME##_t * map) {                                                                    \
        NAME##_drop_entries_(map);                                                                                 \
        if (map->capacity) {                                                                                       \
            memset(map->state, CDS_SLOT_EMPTY, map->capacity);                                                     \
        }                                                                                                          \
        map->size = map->used = 0;                                                                                 \
    }                                                                                                              \
    LINKAGE void NAME##_drop(NAME##_t * map) {                                                                     \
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
        NAME##_drop((NAME##_t *)map);                                                                              \
    }                                                                                                              \
    static void * NAME##_next_(void const * self, void * current) {                                                \
        NAME##_t const * map = (NAME##_t const *)self;                                                             \
        size_t i = current ? (size_t)((NAME##_entry_t *)current - map->data) + 1 : 0;                              \
        while (i < map->capacity && map->state[i] != CDS_SLOT_FULL) {                                              \
            i++;                                                                                                   \
        }                                                                                                          \
        return i < map->capacity ? (void *)&map->data[i] : NULL;                                                   \
    }                                                                                                              \
    static size_t NAME##_slot_(NAME##_t const * map, K const * key) {                                              \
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
    static bool NAME##_rehash_(NAME##_t * map, size_t capacity) {                                                  \
        unsigned char * state = (unsigned char *)cds_calloc_(capacity, 1);                                         \
        NAME##_entry_t * data = (NAME##_entry_t *)cds_alloc_array_(capacity, sizeof(NAME##_entry_t));              \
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
    LINKAGE bool NAME##_reserve(NAME##_t * map, size_t entries) {                                                  \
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
    LINKAGE V * NAME##_find(NAME##_t const * map, K key) {                                                         \
        size_t slot = NAME##_slot_(map, &key);                                                                     \
        return slot == CDS_NOT_FOUND ? NULL : &map->data[slot].value;                                              \
    }                                                                                                              \
    LINKAGE V * NAME##_get_or_insert(NAME##_t * map, K key) {                                                      \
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
        NAME##_entry_t * entry = &map->data[slot];                                                                 \
        memset(entry, 0, sizeof(NAME##_entry_t));                                                                  \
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
    LINKAGE cds_status_t NAME##_insert(NAME##_t * map, K key, V value) {                                           \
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
    LINKAGE bool NAME##_remove(NAME##_t * map, K key) {                                                            \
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
#define CDS_HASH_MAP_FUNCTIONS(NAME, K, V, HASH, EQ, KEY_CLONE, KEY_DROP, VAL_DROP) \
    CDS_HASH_MAP_DEFINE_(, NAME, K, V, HASH, EQ, KEY_CLONE, KEY_DROP, VAL_DROP)

/// Defines the type and the functions (internal linkage) in one place, for a map that is private to one .c file
#define CDS_HASH_MAP_STATIC(NAME, K, V, HASH, EQ, KEY_CLONE, KEY_DROP, VAL_DROP) \
    CDS_HASH_MAP_TYPE(NAME, K, V)                                                \
    CDS_HASH_MAP_DEFINE_(CDS_MAYBE_UNUSED static inline, NAME, K, V, HASH, EQ, KEY_CLONE, KEY_DROP, VAL_DROP)

#endif
