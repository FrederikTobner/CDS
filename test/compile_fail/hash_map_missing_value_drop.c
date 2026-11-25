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

CDS_HASH_MAP_TYPE(table, int, int)
CDS_HASH_MAP_FUNCTIONS(table, int, int, CDS_HASH_VALUE, CDS_EQ_VALUE, CDS_COPY, CDS_NO_DROP) /* VAL_DROP is missing */
