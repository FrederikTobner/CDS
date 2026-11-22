/**
 * @file hash_map.h
 * @brief Hash map template (open addressing with linear probing, the map owns its keys and values)
 *
 * This header has no include guard on purpose: it is a template that is included once per instantiation. Define the
 * parameters, include the header, and it generates a type and its functions. All parameters are undefined again at the
 * end of the header, so the next instantiation can start from scratch.
 *
 * Parameters:
 * - `CDS_HASH_MAP_NAME`               (required) Prefix of everything that is generated
 * - `CDS_HASH_MAP_VAL`                (required) Type of the values
 * - the key, either one of the shorthands
 *     `CDS_HASH_MAP_KEY_CSTR`    NUL terminated strings (`char const *`), the map keeps its own copy
 *     `CDS_HASH_MAP_KEY_U32`     `uint32_t`
 *     `CDS_HASH_MAP_KEY_U64`     `uint64_t`
 *   or all of
 *     `CDS_HASH_MAP_KEY`              Type of the keys
 *     `CDS_HASH_MAP_KEY_HASH(key)`    Hash of a key as size_t (the map mixes the bits, so a simple hash is fine)
 *     `CDS_HASH_MAP_KEY_EQ(a, b)`     Whether two keys are equal
 *   and optionally (for keys that own memory)
 *     `CDS_HASH_MAP_KEY_CLONE(src, dst_ptr)`  Copies a key into the map, returns false if that failed. Default: copy
 *     `CDS_HASH_MAP_KEY_DROP(key_ptr)`        Releases a key of the map. Default: nothing
 * - `CDS_HASH_MAP_VAL_INIT(val_ptr)`  (optional) Initializes the value of a new entry created by update (cannot fail).
 *                                     Default: all bytes zero
 * - `CDS_HASH_MAP_VAL_DROP(val_ptr)`  (optional) Releases a value that is removed, cleared or dropped. Default: nothing
 * - `CDS_HASH_MAP_INITIAL_CAPACITY`   (optional) Number of slots of the first allocation, a power of two >= 4. Default:
 * 8
 * - `CDS_HASH_MAP_ARG`                (optional) Type of the argument of update. Default: the value type
 * - `CDS_HASH_MAP_UPDATE(val_ptr, arg)` (optional) Changes a value, returns false if that failed. Default: assignment.
 *                                     Has to be defined if values need to be dropped
 * - `CDS_HASH_MAP_IMPLEMENTATION`     Define it before the include in exactly one .c file to emit the functions
 *                                     (without it only the types and the declarations are generated)
 *
 * @code
 * // label -> address
 * #define CDS_HASH_MAP_NAME label_map
 * #define CDS_HASH_MAP_KEY_CSTR
 * #define CDS_HASH_MAP_VAL uint16_t
 * #include <cds/hash_map.h>
 *
 * // label -> every address that references it: a map of arrays, update appends to the array of the key
 * #define CDS_HASH_MAP_NAME reference_map
 * #define CDS_HASH_MAP_KEY_CSTR
 * #define CDS_HASH_MAP_VAL address_list_t
 * #define CDS_HASH_MAP_VAL_INIT address_list_init
 * #define CDS_HASH_MAP_VAL_DROP address_list_drop
 * #define CDS_HASH_MAP_ARG uint16_t
 * #define CDS_HASH_MAP_UPDATE address_list_add
 * #include <cds/hash_map.h>
 * @endcode
 *
 * Conventions:
 * - A zero initialized map is a valid empty map, `init` does the same. Nothing is allocated before the first insert.
 * - The map owns clones of its keys. A value that is moved in by `insert` is owned by the map from then on.
 * - An operation that runs out of memory returns CDS_STATUS_ERROR (or false) and leaves the map unchanged.
 * - Pointers to values (`get`, iterators) are invalidated by every insert, update, remove and clear.
 * - The iteration order is unspecified. The map must not be modified while it is iterated.
 * - `NAME_init(t)` and `NAME_drop(t)` are the container contract of CDS, so a map can be the value of another map. The
 *   struct itself belongs to the caller, `drop` releases what it points to and leaves it empty.
 */

#include <cds/common.h>
#include <cds/hash.h>

#ifndef CDS_HASH_MAP_NAME
#error "CDS_HASH_MAP_NAME is not defined"
#endif
#ifndef CDS_HASH_MAP_VAL
#error "CDS_HASH_MAP_VAL is not defined"
#endif

#if defined(CDS_HASH_MAP_KEY_CSTR) || defined(CDS_HASH_MAP_KEY_U32) || defined(CDS_HASH_MAP_KEY_U64)
#if defined(CDS_HASH_MAP_KEY) || defined(CDS_HASH_MAP_KEY_HASH) || defined(CDS_HASH_MAP_KEY_EQ)
#error "A key shorthand (CDS_HASH_MAP_KEY_CSTR, _U32, _U64) can't be combined with CDS_HASH_MAP_KEY, _HASH or _EQ"
#endif
#endif
#ifdef CDS_HASH_MAP_KEY_CSTR
#define CDS_HASH_MAP_KEY                 char const *
#define CDS_HASH_MAP_KEY_HASH(key)       cds_hash_cstr(key)
#define CDS_HASH_MAP_KEY_EQ(a, b)        cds_cstr_equal((a), (b))
#define CDS_HASH_MAP_KEY_CLONE(src, dst) cds_cstr_clone((src), (dst))
#define CDS_HASH_MAP_KEY_DROP(key)       cds_cstr_drop(key)
#endif
#ifdef CDS_HASH_MAP_KEY_U32
#define CDS_HASH_MAP_KEY           uint32_t
#define CDS_HASH_MAP_KEY_HASH(key) cds_hash_u32(key)
#define CDS_HASH_MAP_KEY_EQ(a, b)  ((a) == (b))
#endif
#ifdef CDS_HASH_MAP_KEY_U64
#define CDS_HASH_MAP_KEY           uint64_t
#define CDS_HASH_MAP_KEY_HASH(key) cds_hash_u64(key)
#define CDS_HASH_MAP_KEY_EQ(a, b)  ((a) == (b))
#endif

#ifndef CDS_HASH_MAP_KEY
#error "No key defined: use a key shorthand (CDS_HASH_MAP_KEY_CSTR, _U32, _U64) or CDS_HASH_MAP_KEY"
#endif
#ifndef CDS_HASH_MAP_KEY_HASH
#error "CDS_HASH_MAP_KEY_HASH is not defined"
#endif
#ifndef CDS_HASH_MAP_KEY_EQ
#error "CDS_HASH_MAP_KEY_EQ is not defined"
#endif
#ifndef CDS_HASH_MAP_KEY_CLONE
#define CDS_HASH_MAP_KEY_CLONE(src, dst) (*(dst) = (src), true)
#endif
#ifndef CDS_HASH_MAP_KEY_DROP
#define CDS_HASH_MAP_KEY_DROP(key) ((void)(key))
#endif
#ifndef CDS_HASH_MAP_VAL_INIT
#define CDS_HASH_MAP_VAL_INIT(val) memset((val), 0, sizeof(*(val)))
#endif
#ifndef CDS_HASH_MAP_VAL_DROP
#define CDS_HASH_MAP_VAL_DROP(val) ((void)(val))
#define CDS_HASH_MAP_VAL_DROP_IS_DEFAULT_
#endif
#ifndef CDS_HASH_MAP_ARG
#define CDS_HASH_MAP_ARG CDS_HASH_MAP_VAL
#ifndef CDS_HASH_MAP_UPDATE
#ifndef CDS_HASH_MAP_VAL_DROP_IS_DEFAULT_
#error \
    "CDS_HASH_MAP_VAL_DROP is defined, so CDS_HASH_MAP_UPDATE has to be defined too: assignment would leak the old value"
#endif
#define CDS_HASH_MAP_UPDATE(val, arg) (*(val) = (arg), true)
#endif
#endif
#ifndef CDS_HASH_MAP_UPDATE
#error "CDS_HASH_MAP_ARG is defined but CDS_HASH_MAP_UPDATE is not"
#endif
#ifndef CDS_HASH_MAP_INITIAL_CAPACITY
#define CDS_HASH_MAP_INITIAL_CAPACITY 8
#endif

#define CDS_HM_(suffix) CDS_CAT(CDS_HASH_MAP_NAME, suffix)

typedef struct {
    uint8_t state; /* CDS_SLOT_EMPTY, CDS_SLOT_FULL or CDS_SLOT_DELETED (a tombstone) */
    CDS_HASH_MAP_KEY key;
    CDS_HASH_MAP_VAL val;
} CDS_HM_(_slot_t);

typedef struct {
    CDS_HM_(_slot_t) * slots; ///< NULL as long as nothing was inserted
    size_t capacity;          ///< Number of slots, 0 or a power of two
    size_t size;              ///< Number of entries
    size_t occupied;          ///< Entries + tombstones, this is what the load factor (3/4) is based on
} CDS_HM_(_t);

/// Iterator, see CDS_HM_(_iter)
typedef struct {
    CDS_HM_(_t) const * map;
    size_t index;
    CDS_HASH_MAP_KEY const * key; ///< Key of the current entry, valid after next returned true
    CDS_HASH_MAP_VAL * val;       ///< Value of the current entry, valid after next returned true. May be modified
} CDS_HM_(_iter_t);

/// Initializes an empty map, never allocates
void CDS_HM_(_init)(CDS_HM_(_t) * map);
/// Drops all entries, frees the storage and leaves the map empty (it can be used again)
void CDS_HM_(_drop)(CDS_HM_(_t) * map);
/// Drops all entries but keeps the storage
void CDS_HM_(_clear)(CDS_HM_(_t) * map);
/// Makes room for `count` entries, so that inserting them cannot fail and doesn't invalidate pointers to values
bool CDS_HM_(_reserve)(CDS_HM_(_t) * map, size_t count);
/// The value stored under `key`, NULL if there is none
CDS_HASH_MAP_VAL * CDS_HM_(_get)(CDS_HM_(_t) const * map, CDS_HASH_MAP_KEY key);
bool CDS_HM_(_contains)(CDS_HM_(_t) const * map, CDS_HASH_MAP_KEY key);
/// Inserts an entry if the key is not present yet. The map clones the key.
/// - CDS_STATUS_INSERTED: the value was moved into the map
/// - CDS_STATUS_EXISTING: nothing was changed, the caller still owns the value
/// - CDS_STATUS_ERROR: out of memory, nothing was changed, the caller still owns the value
cds_status_t CDS_HM_(_insert)(CDS_HM_(_t) * map, CDS_HASH_MAP_KEY key, CDS_HASH_MAP_VAL val);
/// Applies CDS_HASH_MAP_UPDATE to the value stored under `key`. If there is none, an entry is created first (the key is
/// cloned and the value initialized with CDS_HASH_MAP_VAL_INIT).
/// - CDS_STATUS_INSERTED: a new entry was created and updated
/// - CDS_STATUS_EXISTING: the value of an existing entry was updated
/// - CDS_STATUS_ERROR: out of memory or the update failed. A new entry is rolled back, an existing one stays as it is
cds_status_t CDS_HM_(_update)(CDS_HM_(_t) * map, CDS_HASH_MAP_KEY key, CDS_HASH_MAP_ARG arg);
/// Removes the entry of `key` and drops its key and value. False if there was none
bool CDS_HM_(_remove)(CDS_HM_(_t) * map, CDS_HASH_MAP_KEY key);

static inline size_t CDS_HM_(_size)(CDS_HM_(_t) const * map) {
    return map->size;
}
static inline size_t CDS_HM_(_capacity)(CDS_HM_(_t) const * map) {
    return map->capacity;
}
static inline bool CDS_HM_(_empty)(CDS_HM_(_t) const * map) {
    return map->size == 0;
}
/// Starts an iteration (unspecified order):  for (T_iter_t it = T_iter(&m); T_next(&it);) { use it.key, it.val }
static inline CDS_HM_(_iter_t) CDS_HM_(_iter)(CDS_HM_(_t) const * map) {
    CDS_HM_(_iter_t) it = {map, 0, NULL, NULL};
    return it;
}
static inline bool CDS_HM_(_next)(CDS_HM_(_iter_t) * it) {
    while (it->index < it->map->capacity) {
        CDS_HM_(_slot_t) * slot = &it->map->slots[it->index++];
        if (slot->state == CDS_SLOT_FULL) {
            it->key = &slot->key;
            it->val = &slot->val;
            return true;
        }
    }
    return false;
}

#ifdef CDS_HASH_MAP_IMPLEMENTATION

void CDS_HM_(_init)(CDS_HM_(_t) * map) {
    map->slots = NULL;
    map->capacity = 0;
    map->size = 0;
    map->occupied = 0;
}

void CDS_HM_(_clear)(CDS_HM_(_t) * map) {
    for (size_t i = 0; i < map->capacity; i++) {
        if (map->slots[i].state == CDS_SLOT_FULL) {
            CDS_HASH_MAP_KEY_DROP(&map->slots[i].key);
            CDS_HASH_MAP_VAL_DROP(&map->slots[i].val);
        }
        map->slots[i].state = CDS_SLOT_EMPTY;
    }
    map->size = 0;
    map->occupied = 0;
}

void CDS_HM_(_drop)(CDS_HM_(_t) * map) {
    CDS_HM_(_clear)(map);
    CDS_FREE(map->slots);
    CDS_HM_(_init)(map);
}

/* Index of the slot of a key, CDS_NOT_FOUND if there is none. Tombstones are skipped: the probe sequence continues */
static size_t CDS_HM_(_probe)(CDS_HM_(_t) const * map, CDS_HASH_MAP_KEY key) {
    if (map->capacity == 0) {
        return CDS_NOT_FOUND;
    }
    size_t mask = map->capacity - 1;
    size_t i = cds_hash_mix((size_t)CDS_HASH_MAP_KEY_HASH(key)) & mask;
    for (size_t probes = 0; probes < map->capacity; probes++, i = (i + 1) & mask) {
        uint8_t state = map->slots[i].state;
        if (state == CDS_SLOT_EMPTY) {
            return CDS_NOT_FOUND;
        }
        if (state == CDS_SLOT_FULL && CDS_HASH_MAP_KEY_EQ(map->slots[i].key, key)) {
            return i;
        }
    }
    return CDS_NOT_FOUND;
}

/* Rebuilds the table with a power of two capacity. The entries are moved: nothing is cloned or dropped, tombstones
 * vanish */
static bool CDS_HM_(_rehash)(CDS_HM_(_t) * map, size_t capacity) {
    if (capacity > SIZE_MAX / sizeof(CDS_HM_(_slot_t))) {
        return false;
    }
    CDS_HM_(_slot_t) * slots = (CDS_HM_(_slot_t) *)CDS_CALLOC(capacity, sizeof(CDS_HM_(_slot_t)));
    if (!slots) {
        return false;
    }
    size_t mask = capacity - 1;
    for (size_t i = 0; i < map->capacity; i++) {
        if (map->slots[i].state != CDS_SLOT_FULL) {
            continue;
        }
        size_t j = cds_hash_mix((size_t)CDS_HASH_MAP_KEY_HASH(map->slots[i].key)) & mask;
        while (slots[j].state != CDS_SLOT_EMPTY) {
            j = (j + 1) & mask;
        }
        slots[j] = map->slots[i];
    }
    CDS_FREE(map->slots);
    map->slots = slots;
    map->capacity = capacity;
    map->occupied = map->size;
    return true;
}

bool CDS_HM_(_reserve)(CDS_HM_(_t) * map, size_t count) {
    if (count == 0) {
        return true;
    }
    size_t capacity = CDS_HASH_MAP_INITIAL_CAPACITY;
    while (capacity - capacity / 4 < count) { /* capacity - capacity / 4 entries fit at the load factor of 3/4 */
        if (capacity > SIZE_MAX / 2) {
            return false;
        }
        capacity *= 2;
    }
    return capacity <= map->capacity || CDS_HM_(_rehash)(map, capacity);
}

/* Makes sure that one more entry can be added without exceeding the load factor of 3/4 (the arithmetic can't overflow)
 */
static bool CDS_HM_(_make_room)(CDS_HM_(_t) * map) {
    if (map->occupied + 1 <= map->capacity - map->capacity / 4) { /* load factor of 3/4 */
        return true;
    }
    size_t capacity = map->capacity ? map->capacity : CDS_HASH_MAP_INITIAL_CAPACITY;
    /* Mostly tombstones: rehashing with the same capacity is enough and keeps the table from growing under churn */
    if (map->capacity && map->size + 1 > map->capacity / 2) {
        if (capacity > SIZE_MAX / 2) {
            return false;
        }
        capacity *= 2;
    }
    return CDS_HM_(_rehash)(map, capacity);
}

static void CDS_HM_(_erase_slot)(CDS_HM_(_t) * map, CDS_HM_(_slot_t) * slot) {
    CDS_HASH_MAP_KEY_DROP(&slot->key);
    CDS_HASH_MAP_VAL_DROP(&slot->val);
    slot->state = CDS_SLOT_DELETED;
    map->size--;
}

/* Finds the entry of a key or creates it (cloning the key, optionally initializing the value) */
static CDS_HM_(_slot_t) *
    CDS_HM_(_find_or_add)(CDS_HM_(_t) * map, CDS_HASH_MAP_KEY key, bool init_value, cds_status_t * status) {
    size_t found = CDS_HM_(_probe)(map, key);
    if (found != CDS_NOT_FOUND) {
        *status = CDS_STATUS_EXISTING;
        return &map->slots[found];
    }
    if (!CDS_HM_(_make_room)(map)) {
        *status = CDS_STATUS_ERROR;
        return NULL;
    }
    size_t mask = map->capacity - 1;
    size_t i = cds_hash_mix((size_t)CDS_HASH_MAP_KEY_HASH(key)) & mask;
    size_t first_deleted = CDS_NOT_FOUND;
    /* Terminates: make_room guarantees that at least one slot is empty */
    while (map->slots[i].state != CDS_SLOT_EMPTY) {
        if (map->slots[i].state == CDS_SLOT_DELETED && first_deleted == CDS_NOT_FOUND) {
            first_deleted = i;
        }
        i = (i + 1) & mask;
    }
    CDS_HM_(_slot_t) * slot = &map->slots[first_deleted != CDS_NOT_FOUND ? first_deleted : i];
    if (!CDS_HASH_MAP_KEY_CLONE(key, &slot->key)) {
        *status = CDS_STATUS_ERROR;
        return NULL;
    }
    if (slot->state == CDS_SLOT_EMPTY) {
        map->occupied++;
    }
    slot->state = CDS_SLOT_FULL;
    map->size++;
    if (init_value) {
        CDS_HASH_MAP_VAL_INIT(&slot->val);
    }
    *status = CDS_STATUS_INSERTED;
    return slot;
}

CDS_HASH_MAP_VAL * CDS_HM_(_get)(CDS_HM_(_t) const * map, CDS_HASH_MAP_KEY key) {
    size_t i = CDS_HM_(_probe)(map, key);
    return i == CDS_NOT_FOUND ? NULL : &map->slots[i].val;
}

bool CDS_HM_(_contains)(CDS_HM_(_t) const * map, CDS_HASH_MAP_KEY key) {
    return CDS_HM_(_probe)(map, key) != CDS_NOT_FOUND;
}

cds_status_t CDS_HM_(_insert)(CDS_HM_(_t) * map, CDS_HASH_MAP_KEY key, CDS_HASH_MAP_VAL val) {
    cds_status_t status;
    CDS_HM_(_slot_t) * slot = CDS_HM_(_find_or_add)(map, key, false, &status);
    if (status == CDS_STATUS_INSERTED) {
        slot->val = val;
    }
    return status;
}

cds_status_t CDS_HM_(_update)(CDS_HM_(_t) * map, CDS_HASH_MAP_KEY key, CDS_HASH_MAP_ARG arg) {
    cds_status_t status;
    CDS_HM_(_slot_t) * slot = CDS_HM_(_find_or_add)(map, key, true, &status);
    if (status == CDS_STATUS_ERROR) {
        return status;
    }
    if (!CDS_HASH_MAP_UPDATE(&slot->val, arg)) {
        if (status == CDS_STATUS_INSERTED) {
            CDS_HM_(_erase_slot)(map, slot);
        }
        return CDS_STATUS_ERROR;
    }
    return status;
}

bool CDS_HM_(_remove)(CDS_HM_(_t) * map, CDS_HASH_MAP_KEY key) {
    size_t i = CDS_HM_(_probe)(map, key);
    if (i == CDS_NOT_FOUND) {
        return false;
    }
    CDS_HM_(_erase_slot)(map, &map->slots[i]);
    return true;
}

#endif /* CDS_HASH_MAP_IMPLEMENTATION */

#undef CDS_HM_
#undef CDS_HASH_MAP_NAME
#undef CDS_HASH_MAP_VAL
#undef CDS_HASH_MAP_KEY
#undef CDS_HASH_MAP_KEY_CSTR
#undef CDS_HASH_MAP_KEY_U32
#undef CDS_HASH_MAP_KEY_U64
#undef CDS_HASH_MAP_KEY_HASH
#undef CDS_HASH_MAP_KEY_EQ
#undef CDS_HASH_MAP_KEY_CLONE
#undef CDS_HASH_MAP_KEY_DROP
#undef CDS_HASH_MAP_VAL_INIT
#undef CDS_HASH_MAP_VAL_DROP
#undef CDS_HASH_MAP_VAL_DROP_IS_DEFAULT_
#undef CDS_HASH_MAP_ARG
#undef CDS_HASH_MAP_UPDATE
#undef CDS_HASH_MAP_INITIAL_CAPACITY
