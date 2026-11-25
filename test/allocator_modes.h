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

/* The same small set of containers instantiated with the three ways to configure the allocator:
 *   full    all four hooks (CDS_MALLOC, CDS_FREE, CDS_CALLOC, CDS_REALLOC)
 *   minimal only CDS_MALLOC and CDS_FREE, calloc and realloc are emulated
 *   libc    no hooks, malloc, calloc, realloc and free
 * The names of the containers start with the mode, the macros keep the three sets identical. */
#ifndef CDS_TEST_ALLOCATOR_MODES_H
#define CDS_TEST_ALLOCATOR_MODES_H

#include "cds/cds.h"

#define ALLOCATOR_SET_TYPES(PFX)                               \
    CDS_DYNAMIC_ARRAY_TYPE(PFX##_ints, int)                    \
    CDS_DYNAMIC_ARRAY_PROTOTYPES(PFX##_ints, int)              \
    CDS_HASH_MAP_TYPE(PFX##_words, char const *, int)          \
    CDS_HASH_MAP_PROTOTYPES(PFX##_words, char const *, int)    \
    CDS_HASH_MAP_TYPE(PFX##_lists, char const *, PFX##_ints_t) \
    CDS_HASH_MAP_PROTOTYPES(PFX##_lists, char const *, PFX##_ints_t)

#define ALLOCATOR_SET_FUNCTIONS(PFX)                                                                                  \
    CDS_DYNAMIC_ARRAY_FUNCTIONS(PFX##_ints, int, CDS_NO_DROP)                                                         \
    CDS_HASH_MAP_FUNCTIONS(PFX##_words, char const *, int, cds_cstr_hash, cds_cstr_eq, cds_cstr_clone, cds_cstr_drop, \
                           CDS_NO_DROP)                                                                               \
    CDS_HASH_MAP_FUNCTIONS(PFX##_lists, char const *, PFX##_ints_t, cds_cstr_hash, cds_cstr_eq, cds_cstr_clone,       \
                           cds_cstr_drop, PFX##_ints_drop)

#ifdef __cplusplus
extern "C" {
#endif

ALLOCATOR_SET_TYPES(full)
ALLOCATOR_SET_TYPES(minimal)
ALLOCATOR_SET_TYPES(libc)

#ifdef __cplusplus
}
#endif

#endif
