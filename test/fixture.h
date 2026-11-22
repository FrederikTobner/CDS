#ifndef CDS_TEST_FIXTURE_H
#define CDS_TEST_FIXTURE_H

#include <gtest/gtest.h>

#include "fault_alloc.h"
#include "instances.h"

/// Every test checks that it didn't leak: all containers use the allocator that counts the live allocations
class CdsTest : public ::testing::Test {
  protected:
    void SetUp() override {
        cds_test_alloc_forget();
        cds_test_drop_count = 0;
    }

    void TearDown() override {
        cds_test_alloc_reset();
        EXPECT_EQ(cds_test_alloc_live(), 0u) << "memory was leaked";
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
