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

#ifndef CDS_TEST_FIXTURE_H
#define CDS_TEST_FIXTURE_H

#include <gtest/gtest.h>

#include "fault_alloc.h"
#include "instances.h"

/// Every test checks that it didn't leak: the containers of instances.c use the allocator that counts the live
/// allocations
class CdsTest : public ::testing::Test {
  protected:
    void SetUp() override {
        cds_test_alloc_forget();
        cds_test_drop_count = 0;
        cds_test_drop_id_sum = 0;
        cds_test_key_drop_count = 0;
        cds_test_key_clone_count = 0;
        cds_test_clone_fail = 0;
    }

    void TearDown() override {
        cds_test_alloc_reset();
        cds_test_clone_fail = 0;
        EXPECT_EQ(cds_test_alloc_live(), 0u) << "memory was leaked";
        EXPECT_EQ(cds_test_free_null_calls(), 0u) << "the containers must never pass NULL to CDS_FREE";
    }
};

/// Runs a scenario again and again, and lets a different allocation fail each time (the first, the second, ...), until
/// a run without a failure shows that all failure points were covered. The scenario has to clean up after itself and
/// check that a failed operation left its container unchanged. Afterwards nothing may be left allocated
template <typename Scenario> void ForEveryAllocationFailure(Scenario scenario) {
    for (size_t successes = 0; successes < 100000; successes++) {
        cds_test_alloc_fail_after(successes);
        scenario();
        bool failureWasInjected = cds_test_alloc_calls() > successes;
        cds_test_alloc_reset();
        ASSERT_EQ(cds_test_alloc_live(), 0u) << "memory leaked when allocation " << successes << " failed";
        if (!failureWasInjected) {
            return;
        }
    }
    FAIL() << "the scenario never ran without a failure";
}

#endif
