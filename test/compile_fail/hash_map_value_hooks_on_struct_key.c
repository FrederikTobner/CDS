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

#include "cds/hash_map.h"
#include "cds/hooks.h"

typedef struct {
    int x, y;
} point;

CDS_HASH_MAP_TYPE(table, point, int)
/* CDS_HASH_VALUE compares numbers and pointers, a struct has to say how it is hashed (for example CDS_HASH_BYTES) */
CDS_HASH_MAP_FUNCTIONS(table, point, int, CDS_HASH_VALUE, CDS_EQ_VALUE, CDS_COPY, CDS_NO_DROP, CDS_NO_DROP)
