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

/* Only the two required hooks: the containers emulate calloc with malloc and memset, and realloc with malloc, memcpy
 * and free */
#define CDS_MALLOC(size)  cds_test_malloc(size)
#define CDS_FREE(pointer) cds_test_free(pointer)

#include "allocator_modes.h"

ALLOCATOR_SET_FUNCTIONS(minimal)
