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

#include "fault_alloc.h"

#define CDS_MALLOC(size)           cds_test_malloc(size)
#define CDS_FREE(pointer)          cds_test_free(pointer)
#define CDS_CALLOC(count, size)    cds_test_calloc(count, size)
#define CDS_REALLOC(pointer, size) cds_test_realloc(pointer, size)

#include "allocator_modes.h"

ALLOCATOR_SET_FUNCTIONS(full)
