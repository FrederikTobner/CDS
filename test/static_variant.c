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

/* Containers that are private to this file: the macros generate the types and static functions in one place, no header
 * and no prototypes are needed. Not all operations are used, which must not cause a warning. */
#include "instances.h"

CDS_DYNAMIC_ARRAY_STATIC(word_array, char const *, cds_cstr_drop)
CDS_HASH_MAP_STATIC(word_count, char const *, int, cds_cstr_hash, cds_cstr_eq, cds_cstr_clone, cds_cstr_drop,
                    CDS_NO_DROP)
/* The name is used as it is: a name that ends with _t is the type, and the prefix of the functions */
CDS_DYNAMIC_ARRAY_STATIC(small_ints_t, int, CDS_NO_DROP)

/// Counts words, remembers the order of their first appearance and returns the number of distinct words * 1000 + the
/// number of times the most frequent word appeared
size_t static_variant_run(void) {
    word_count counts = {0};
    word_array order = {0};
    char const * text[] = {"to", "be", "or", "not", "to", "be", "that", "is", "the", "question", "to"};
    for (size_t i = 0; i < sizeof text / sizeof text[0]; i++) {
        int * count = word_count_get_or_insert(&counts, text[i]);
        if (count && (*count)++ == 0) {
            char const * copy = NULL;
            if (cds_cstr_clone(&text[i], &copy) && !word_array_add(&order, copy)) {
                cds_cstr_drop(&copy);
            }
        }
    }
    size_t distinct = 0;
    int most = 0;
    CDS_FOREACH(word, &order) {
        distinct++;
        int * count = word_count_find(&counts, *word);
        if (count && *count > most) {
            most = *count;
        }
    }
    small_ints_t small = {0};
    if (!small_ints_t_add(&small, 7) || small.size != 1 || small.data[0] != 7) {
        distinct = 0;
    }
    CDS_DROP(&small);
    CDS_DROP(&order);
    CDS_DROP(&counts);
    return distinct * 1000 + (size_t)most;
}
