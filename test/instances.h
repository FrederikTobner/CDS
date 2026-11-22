/* The instantiations of the templates that are tested. The declarations are included by the C++ tests, the C file
 * instances.c defines the *_IMPLEMENTATION macros (and the allocator) before it includes this header. */
#ifndef CDS_TEST_INSTANCES_H
#define CDS_TEST_INSTANCES_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    int x;
    int y;
} point_t;

typedef struct {
    uint32_t key;
    uint32_t val;
} pair_t;

/// Number of elements dropped by counted_array
extern int cds_test_drop_count;

/* Hooks that are implemented in instances.c */
void string_drop(char ** string);
void count_drop(int * element);
bool point_equal(point_t a, point_t b);
size_t point_hash(point_t point);
bool checked_update(int * value, int arg);
bool replace_owned(char ** value, char * arg);

/* ---- dynamic arrays ---- */

#define CDS_DYNAMIC_ARRAY_NAME           int_array
#define CDS_DYNAMIC_ARRAY_ELEM           int
#define CDS_DYNAMIC_ARRAY_ELEM_EQ(a, b)  ((a) == (b))
#define CDS_DYNAMIC_ARRAY_ELEM_CMP(a, b) (((a) > (b)) - ((a) < (b)))
#include <cds/dynamic_array.h>

/* counts how often the drop hook is called */
#define CDS_DYNAMIC_ARRAY_NAME               counted_array
#define CDS_DYNAMIC_ARRAY_ELEM               int
#define CDS_DYNAMIC_ARRAY_ELEM_DROP(element) count_drop(element)
#include <cds/dynamic_array.h>

/* elements that own memory */
#define CDS_DYNAMIC_ARRAY_NAME               string_array
#define CDS_DYNAMIC_ARRAY_ELEM               char *
#define CDS_DYNAMIC_ARRAY_ELEM_DROP(element) string_drop(element)
#include <cds/dynamic_array.h>

/* elements that are bigger than a machine word */
#define CDS_DYNAMIC_ARRAY_NAME          point_array
#define CDS_DYNAMIC_ARRAY_ELEM          point_t
#define CDS_DYNAMIC_ARRAY_ELEM_EQ(a, b) point_equal((a), (b))
#include <cds/dynamic_array.h>

/* an array of arrays: the element type is a container */
#define CDS_DYNAMIC_ARRAY_NAME               array_array
#define CDS_DYNAMIC_ARRAY_ELEM               int_array_t
#define CDS_DYNAMIC_ARRAY_ELEM_DROP(element) int_array_drop(element)
#include <cds/dynamic_array.h>

/* ---- hash maps ---- */

/* string keys, plain values */
#define CDS_HASH_MAP_NAME str_int_map
#define CDS_HASH_MAP_KEY_CSTR
#define CDS_HASH_MAP_VAL int
#include <cds/hash_map.h>

#define CDS_HASH_MAP_NAME u32_map
#define CDS_HASH_MAP_KEY_U32
#define CDS_HASH_MAP_VAL uint32_t
#include <cds/hash_map.h>

#define CDS_HASH_MAP_NAME u64_map
#define CDS_HASH_MAP_KEY_U64
#define CDS_HASH_MAP_VAL uint64_t
#include <cds/hash_map.h>

/* every key has the same hash: all operations have to work along one long probe sequence */
#define CDS_HASH_MAP_NAME          collide_map
#define CDS_HASH_MAP_KEY           uint32_t
#define CDS_HASH_MAP_KEY_HASH(key) ((size_t)42)
#define CDS_HASH_MAP_KEY_EQ(a, b)  ((a) == (b))
#define CDS_HASH_MAP_VAL           int
#include <cds/hash_map.h>

/* a hash function that is as weak as it gets (the map mixes the bits) and a smaller first allocation */
#define CDS_HASH_MAP_NAME             identity_map
#define CDS_HASH_MAP_KEY              uint64_t
#define CDS_HASH_MAP_KEY_HASH(key)    ((size_t)(key))
#define CDS_HASH_MAP_KEY_EQ(a, b)     ((a) == (b))
#define CDS_HASH_MAP_VAL              uint64_t
#define CDS_HASH_MAP_INITIAL_CAPACITY 4
#include <cds/hash_map.h>

/* a struct as key with its own hash and equality */
#define CDS_HASH_MAP_NAME          point_map
#define CDS_HASH_MAP_KEY           point_t
#define CDS_HASH_MAP_KEY_HASH(key) point_hash(key)
#define CDS_HASH_MAP_KEY_EQ(a, b)  point_equal((a), (b))
#define CDS_HASH_MAP_VAL           int
#include <cds/hash_map.h>

/* values that are containers: label -> all addresses that reference it, update appends to the array of the key */
#define CDS_HASH_MAP_NAME reference_map
#define CDS_HASH_MAP_KEY_CSTR
#define CDS_HASH_MAP_VAL      int_array_t
#define CDS_HASH_MAP_VAL_INIT int_array_init
#define CDS_HASH_MAP_VAL_DROP int_array_drop
#define CDS_HASH_MAP_ARG      int
#define CDS_HASH_MAP_UPDATE   int_array_add
#include <cds/hash_map.h>

/* a map in a map: update puts a pair into the inner map of the key */
bool nested_put(u32_map_t * map, pair_t pair);
#define CDS_HASH_MAP_NAME nested_map
#define CDS_HASH_MAP_KEY_CSTR
#define CDS_HASH_MAP_VAL      u32_map_t
#define CDS_HASH_MAP_VAL_INIT u32_map_init
#define CDS_HASH_MAP_VAL_DROP u32_map_drop
#define CDS_HASH_MAP_ARG      pair_t
#define CDS_HASH_MAP_UPDATE   nested_put
#include <cds/hash_map.h>

/* values that own memory, update replaces the value and releases the old one */
#define CDS_HASH_MAP_NAME owned_map
#define CDS_HASH_MAP_KEY_CSTR
#define CDS_HASH_MAP_VAL             char *
#define CDS_HASH_MAP_VAL_DROP(value) string_drop(value)
#define CDS_HASH_MAP_ARG             char *
#define CDS_HASH_MAP_UPDATE          replace_owned
#include <cds/hash_map.h>

/* an update that fails for negative arguments */
#define CDS_HASH_MAP_NAME checked_map
#define CDS_HASH_MAP_KEY_CSTR
#define CDS_HASH_MAP_VAL    int
#define CDS_HASH_MAP_ARG    int
#define CDS_HASH_MAP_UPDATE checked_update
#include <cds/hash_map.h>

#ifdef __cplusplus
}
#endif

#endif
