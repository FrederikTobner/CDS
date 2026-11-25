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

/* Compiled as strict C99 (-std=c99 -Wpedantic): the containers must not need anything newer than that */
#include "cds/cds.h"

CDS_DYNAMIC_ARRAY_STATIC(numbers, int, CDS_NO_DROP)
CDS_HASH_MAP_STATIC(lookup, char const *, numbers_t, cds_cstr_hash, cds_cstr_eq, cds_cstr_clone, cds_cstr_drop,
                    numbers_drop)

int cds_c99_check(void);

int cds_c99_check(void) {
    lookup_t map = {0};
    numbers_t * list = lookup_get_or_insert(&map, "key");
    int result = list && numbers_add(list, 42) ? list->data[0] : -1;
    cds_drop(&map);
    return result;
}
