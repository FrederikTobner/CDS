/**
 * @file hash.h
 * @brief Hash functions and the key operations for the common key types of the hash map
 *
 * The hash map additionally mixes the bits of every hash (so a weak hash function like the identity is fine), the
 * functions here are meant as building blocks for HASH_MAP_KEY_HASH.
 */
#ifndef CDS_HASH_H
#define CDS_HASH_H

#include <cds/common.h>

/// Mixes the bits of a hash value (the finalizer of MurmurHash3), every input bit affects every output bit
static inline size_t cds_hash_mix(size_t hash) {
    uint64_t h = (uint64_t)hash;
    h ^= h >> 33;
    h *= UINT64_C(0xff51afd7ed558ccd);
    h ^= h >> 33;
    h *= UINT64_C(0xc4ceb9fe1a85ec53);
    h ^= h >> 33;
    return (size_t)h;
}

/// FNV-1a of a block of memory
static inline size_t cds_hash_bytes(void const * data, size_t size) {
    uint64_t h = UINT64_C(14695981039346656037);
    unsigned char const * bytes = (unsigned char const *)data;
    for (size_t i = 0; i < size; i++) {
        h ^= bytes[i];
        h *= UINT64_C(1099511628211);
    }
    return (size_t)h;
}

/// FNV-1a of a NUL terminated string (without the terminator)
static inline size_t cds_hash_cstr(char const * string) {
    uint64_t h = UINT64_C(14695981039346656037);
    for (; *string; string++) {
        h ^= (unsigned char)*string;
        h *= UINT64_C(1099511628211);
    }
    return (size_t)h;
}

static inline size_t cds_hash_u32(uint32_t value) {
    return cds_hash_mix((size_t)value);
}

static inline size_t cds_hash_u64(uint64_t value) {
    return cds_hash_mix((size_t)value);
}

static inline bool cds_cstr_equal(char const * a, char const * b) {
    return strcmp(a, b) == 0;
}

/// Copies a string with the allocator of the templates, returns false if the allocation failed
static inline bool cds_cstr_clone(char const * source, char const ** destination) {
    size_t size = strlen(source) + 1;
    char * copy = (char *)CDS_MALLOC(size);
    if (!copy) {
        return false;
    }
    memcpy(copy, source, size);
    *destination = copy;
    return true;
}

static inline void cds_cstr_drop(char const ** string) {
    /* The string was allocated by cds_cstr_clone, so it is fine to release it. The union avoids a cast that drops const
     */
    union {
        char const * constant;
        char * mutable_string;
    } owned;
    owned.constant = *string;
    CDS_FREE(owned.mutable_string);
    *string = NULL;
}

#endif
