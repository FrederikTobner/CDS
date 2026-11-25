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

/* The instantiations the tests use. The declarations are shared with the C++ tests, the functions are generated in
 * instances.c, which is compiled as C23, like the code of a user of the library. */
#ifndef CDS_TEST_INSTANCES_H
#define CDS_TEST_INSTANCES_H

#include <stddef.h>
#include <stdint.h>

#include "cds/cds.h"

#ifdef __cplusplus
extern "C" {
#endif

/// An element that counts when its drop hook runs
typedef struct {
    int id;
} tracked;

/// A large element
typedef struct {
    double weight;
    char name[24];
    uint64_t id;
} big;

typedef struct {
    uint8_t x, y;
} point;

/// A key that is larger than a word and has no padding
typedef struct {
    uint32_t a;
    uint32_t b;
    uint64_t c;
} wide_key;

/* Arrays */
CDS_DYNAMIC_ARRAY_TYPE(int_array, int)
CDS_DYNAMIC_ARRAY_PROTOTYPES(int_array, int)
CDS_DYNAMIC_ARRAY_TYPE(tracked_array, tracked)
CDS_DYNAMIC_ARRAY_PROTOTYPES(tracked_array, tracked)
CDS_DYNAMIC_ARRAY_TYPE(string_array, char *)
CDS_DYNAMIC_ARRAY_PROTOTYPES(string_array, char *)
CDS_DYNAMIC_ARRAY_TYPE(big_array, big)
CDS_DYNAMIC_ARRAY_PROTOTYPES(big_array, big)
CDS_DYNAMIC_ARRAY_TYPE(nested_array, int_array_t)
CDS_DYNAMIC_ARRAY_PROTOTYPES(nested_array, int_array_t)

/* Hash maps */
CDS_HASH_MAP_TYPE(counter, uint32_t, uint32_t)
CDS_HASH_MAP_PROTOTYPES(counter, uint32_t, uint32_t)
CDS_HASH_MAP_TYPE(collide, uint32_t, uint32_t) /* every key has the same hash */
CDS_HASH_MAP_PROTOTYPES(collide, uint32_t, uint32_t)
CDS_HASH_MAP_TYPE(names, char const *, int) /* copies of the keys */
CDS_HASH_MAP_PROTOTYPES(names, char const *, int)
CDS_HASH_MAP_TYPE(owned, char const *, int) /* takes the keys over */
CDS_HASH_MAP_PROTOTYPES(owned, char const *, int)
CDS_HASH_MAP_TYPE(nocase, char const *, int)
CDS_HASH_MAP_PROTOTYPES(nocase, char const *, int)
CDS_HASH_MAP_TYPE(refs, char const *, int_array_t)
CDS_HASH_MAP_PROTOTYPES(refs, char const *, int_array_t)
CDS_HASH_MAP_TYPE(outer, uint32_t, counter_t)
CDS_HASH_MAP_PROTOTYPES(outer, uint32_t, counter_t)
CDS_HASH_MAP_TYPE(point_set, point, cds_unit)
CDS_HASH_MAP_PROTOTYPES(point_set, point, cds_unit)
CDS_HASH_MAP_TYPE(graph, uint32_t, point_set_t)
CDS_HASH_MAP_PROTOTYPES(graph, uint32_t, point_set_t)
CDS_DYNAMIC_ARRAY_TYPE(graph_array, graph_t)
CDS_DYNAMIC_ARRAY_PROTOTYPES(graph_array, graph_t)
CDS_HASH_MAP_TYPE(tracked_map, uint32_t, tracked)
CDS_HASH_MAP_PROTOTYPES(tracked_map, uint32_t, tracked)
CDS_HASH_MAP_TYPE(flaky, uint32_t, int) /* the key clone fails on demand */
CDS_HASH_MAP_PROTOTYPES(flaky, uint32_t, int)
CDS_HASH_MAP_TYPE(wide_map, wide_key, big)
CDS_HASH_MAP_PROTOTYPES(wide_map, wide_key, big)

/* What the hooks counted */
extern size_t cds_test_drop_count; /* element and value hooks */
extern long cds_test_drop_id_sum;  /* sum of the ids of the dropped tracked elements */
extern size_t cds_test_key_drop_count;
extern size_t cds_test_key_clone_count;
extern int cds_test_clone_fail; /* the clone hook of the flaky map fails while this is set */

/* Operations that need foreach, which can't be used from C++ */
size_t int_array_sum(int_array_t const * array);
size_t int_array_count_until(int_array_t const * array, int stop);
size_t counter_sum_values(counter_t const * map);
size_t counter_visit_each_key_once(counter_t const * map, uint32_t key_limit);
size_t counter_count_until_value(counter_t const * map, uint32_t value);
size_t counter_collect(counter_t const * map, uint32_t * keys, uint32_t * values, size_t capacity);
size_t refs_total_entries(refs_t const * map);
size_t outer_total_values(outer_t const * map);
size_t graph_array_total_points(graph_array_t const * array);

/* The static variant, defined in static_variant.c */
size_t static_variant_run(void);

#ifdef __cplusplus
}
#endif

#endif
