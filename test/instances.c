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

/* The allocator is replaced before the first CDS header: all four hooks, so the full path of the allocator is used */
#include "fault_alloc.h"

#define CDS_MALLOC(size)           cds_test_malloc(size)
#define CDS_FREE(pointer)          cds_test_free(pointer)
#define CDS_CALLOC(count, size)    cds_test_calloc(count, size)
#define CDS_REALLOC(pointer, size) cds_test_realloc(pointer, size)

#include "instances.h"

size_t cds_test_drop_count = 0;
long cds_test_drop_id_sum = 0;
size_t cds_test_key_drop_count = 0;
size_t cds_test_key_clone_count = 0;
int cds_test_clone_fail = 0;

/* ---- hooks ---- */
static void tracked_drop(tracked * element) {
    cds_test_drop_count++;
    cds_test_drop_id_sum += element->id;
}

static void string_drop(char ** string) {
    cds_test_drop_count++;
    cds_test_free(*string);
    *string = NULL;
}

static size_t u32_hash_zero(uint32_t const * key) {
    (void)key;
    return 0;
}

static void tracked_key_drop(uint32_t * key) {
    (void)key;
    cds_test_key_drop_count++;
}

static bool tracked_key_clone(uint32_t const * source, uint32_t * destination) {
    *destination = *source;
    cds_test_key_clone_count++;
    return true;
}

static bool flaky_key_clone(uint32_t const * source, uint32_t * destination) {
    if (cds_test_clone_fail) {
        return false;
    }
    *destination = *source;
    return true;
}

static char lower(char c) {
    return (c >= 'A' && c <= 'Z') ? (char)(c - 'A' + 'a') : c;
}

static size_t nocase_hash(char const * const * key) {
    size_t hash = 7;
    for (char const * c = *key; *c; c++) {
        hash = hash * 33 + (size_t)(unsigned char)lower(*c);
    }
    return hash;
}

static bool nocase_eq(char const * const * a, char const * const * b) {
    char const * x = *a;
    char const * y = *b;
    while (*x && lower(*x) == lower(*y)) {
        x++;
        y++;
    }
    return lower(*x) == lower(*y);
}

/* ---- instantiations ---- */
CDS_DYNAMIC_ARRAY_FUNCTIONS(int_array, int, CDS_NO_DROP)
CDS_DYNAMIC_ARRAY_FUNCTIONS(tracked_array, tracked, tracked_drop)
CDS_DYNAMIC_ARRAY_FUNCTIONS(string_array, char *, string_drop)
CDS_DYNAMIC_ARRAY_FUNCTIONS(big_array, big, CDS_NO_DROP)
CDS_DYNAMIC_ARRAY_FUNCTIONS(nested_array, int_array_t, int_array_drop)

CDS_HASH_MAP_FUNCTIONS(counter, uint32_t, uint32_t, CDS_HASH_VALUE, CDS_EQ_VALUE, CDS_COPY, CDS_NO_DROP, CDS_NO_DROP)
CDS_HASH_MAP_FUNCTIONS(collide, uint32_t, uint32_t, u32_hash_zero, CDS_EQ_VALUE, CDS_COPY, CDS_NO_DROP, CDS_NO_DROP)
CDS_HASH_MAP_FUNCTIONS(names, char const *, int, cds_cstr_hash, cds_cstr_eq, cds_cstr_clone, cds_cstr_drop, CDS_NO_DROP)
CDS_HASH_MAP_FUNCTIONS(owned, char const *, int, cds_cstr_hash, cds_cstr_eq, CDS_COPY, cds_cstr_drop, CDS_NO_DROP)
CDS_HASH_MAP_FUNCTIONS(nocase, char const *, int, nocase_hash, nocase_eq, cds_cstr_clone, cds_cstr_drop, CDS_NO_DROP)
CDS_HASH_MAP_FUNCTIONS(refs, char const *, int_array_t, cds_cstr_hash, cds_cstr_eq, cds_cstr_clone, cds_cstr_drop,
                       int_array_drop)
CDS_HASH_MAP_FUNCTIONS(outer, uint32_t, counter_t, CDS_HASH_VALUE, CDS_EQ_VALUE, CDS_COPY, CDS_NO_DROP, counter_drop)
CDS_HASH_MAP_FUNCTIONS(point_set, point, cds_unit, CDS_HASH_BYTES, CDS_EQ_BYTES, CDS_COPY, CDS_NO_DROP, CDS_NO_DROP)
CDS_HASH_MAP_FUNCTIONS(graph, uint32_t, point_set_t, CDS_HASH_VALUE, CDS_EQ_VALUE, CDS_COPY, CDS_NO_DROP,
                       point_set_drop)
CDS_DYNAMIC_ARRAY_FUNCTIONS(graph_array, graph_t, graph_drop)
CDS_HASH_MAP_FUNCTIONS(tracked_map, uint32_t, tracked, CDS_HASH_VALUE, CDS_EQ_VALUE, tracked_key_clone,
                       tracked_key_drop, tracked_drop)
CDS_HASH_MAP_FUNCTIONS(flaky, uint32_t, int, CDS_HASH_VALUE, CDS_EQ_VALUE, flaky_key_clone, CDS_NO_DROP, CDS_NO_DROP)
CDS_HASH_MAP_FUNCTIONS(wide_map, wide_key, big, CDS_HASH_BYTES, CDS_EQ_BYTES, CDS_COPY, CDS_NO_DROP, CDS_NO_DROP)

/* ---- operations that use foreach ---- */
size_t int_array_sum(int_array_t const * array) {
    size_t sum = 0;
    foreach (element, array) {
        sum += (size_t)*element;
    }
    return sum;
}

size_t int_array_count_until(int_array_t const * array, int stop) {
    size_t count = 0;
    foreach (element, array) {
        count++;
        if (*element == stop) {
            break;
        }
    }
    return count;
}

size_t counter_sum_values(counter_t const * map) {
    size_t sum = 0;
    foreach (entry, map) {
        sum += entry->value;
    }
    return sum;
}

/* Returns the number of keys below the limit that were visited exactly once, or 0 if a key was visited twice */
size_t counter_visit_each_key_once(counter_t const * map, uint32_t key_limit) {
    unsigned char visited[4096] = {0};
    if (key_limit > sizeof visited) {
        return 0;
    }
    size_t count = 0;
    foreach (entry, map) {
        if (entry->key >= key_limit || visited[entry->key]) {
            return 0;
        }
        visited[entry->key] = 1;
        count++;
    }
    return count;
}

size_t counter_count_until_value(counter_t const * map, uint32_t value) {
    size_t count = 0;
    foreach (entry, map) {
        count++;
        if (entry->value == value) {
            break;
        }
    }
    return count;
}

size_t counter_collect(counter_t const * map, uint32_t * keys, uint32_t * values, size_t capacity) {
    size_t count = 0;
    foreach (entry, map) {
        if (count < capacity) {
            keys[count] = entry->key;
            values[count] = entry->value;
        }
        count++;
    }
    return count;
}

size_t refs_total_entries(refs_t const * map) {
    size_t total = 0;
    foreach (entry, map) {
        foreach (element, &entry->value) {
            total += (size_t)*element;
        }
    }
    return total;
}

size_t outer_total_values(outer_t const * map) {
    size_t total = 0;
    foreach (entry, map) {
        total += counter_sum_values(&entry->value);
    }
    return total;
}

size_t graph_array_total_points(graph_array_t const * array) {
    size_t total = 0;
    foreach (graph_entry, array) {
        foreach (node, graph_entry) {
            total += node->value.size;
        }
    }
    return total;
}
