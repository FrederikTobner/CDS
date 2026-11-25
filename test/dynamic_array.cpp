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

#include <cstdint>
#include <cstring>
#include <vector>

#include "fixture.h"

TEST_F(CdsTest, ArrayZeroInitialisedIsEmpty) {
    int_array_t array = {};
    EXPECT_EQ(array.size, 0u);
    EXPECT_EQ(array.capacity, 0u);
    EXPECT_EQ(array.data, nullptr);
    EXPECT_EQ(int_array_sum(&array), 0u);
    int_array_clear(&array);
    int_array_drop(&array);
    cds_drop(&array);
    EXPECT_EQ(cds_test_alloc_calls(), 0u);
}

TEST_F(CdsTest, ArrayAddGrowsAndKeepsTheElements) {
    int_array_t array = {};
    for (int i = 0; i < 1000; i++) {
        ASSERT_TRUE(int_array_add(&array, i * 3));
    }
    ASSERT_EQ(array.size, 1000u);
    EXPECT_EQ(array.capacity, 1024u);
    for (int i = 0; i < 1000; i++) {
        ASSERT_EQ(array.data[i], i * 3);
    }
    int_array_drop(&array);
}

TEST_F(CdsTest, ArrayAddReportsOutOfMemoryAndKeepsTheArray) {
    int_array_t array = {};
    for (int i = 0; i < 4; i++) {
        ASSERT_TRUE(int_array_add(&array, i));
    }
    cds_test_alloc_fail_after(0);
    EXPECT_FALSE(int_array_add(&array, 99)); // the fifth element needs a bigger block
    cds_test_alloc_reset();
    ASSERT_EQ(array.size, 4u);
    EXPECT_EQ(array.capacity, 4u);
    for (int i = 0; i < 4; i++) {
        EXPECT_EQ(array.data[i], i);
    }
    EXPECT_TRUE(int_array_add(&array, 4)); // and it works again afterwards
    EXPECT_EQ(array.size, 5u);
    int_array_drop(&array);
}

TEST_F(CdsTest, ArrayReserveGrowsButNeverShrinks) {
    int_array_t array = {};
    EXPECT_TRUE(int_array_reserve(&array, 0));
    EXPECT_EQ(array.data, nullptr);
    EXPECT_TRUE(int_array_reserve(&array, 100));
    EXPECT_EQ(array.capacity, 128u);
    int * before = array.data;
    EXPECT_TRUE(int_array_reserve(&array, 10));
    EXPECT_EQ(array.capacity, 128u);
    EXPECT_EQ(array.data, before);
    EXPECT_EQ(array.size, 0u);
    int_array_drop(&array);
}

TEST_F(CdsTest, ArrayReserveFailsWithoutAllocatingIfTheSizeOverflows) {
    int_array_t array = {};
    EXPECT_FALSE(int_array_reserve(&array, SIZE_MAX));
    EXPECT_FALSE(int_array_reserve(&array, SIZE_MAX / 2));
    EXPECT_FALSE(int_array_reserve(&array, SIZE_MAX / sizeof(int) + 1));
    EXPECT_EQ(cds_test_alloc_calls(), 0u);
    EXPECT_EQ(array.data, nullptr);
    EXPECT_EQ(array.capacity, 0u);
}

TEST_F(CdsTest, ArrayReserveFailureKeepsTheArray) {
    int_array_t array = {};
    ASSERT_TRUE(int_array_add(&array, 7));
    cds_test_alloc_fail_after(0);
    EXPECT_FALSE(int_array_reserve(&array, 1000));
    cds_test_alloc_reset();
    EXPECT_EQ(array.size, 1u);
    EXPECT_EQ(array.capacity, 4u);
    EXPECT_EQ(array.data[0], 7);
    int_array_drop(&array);
}

TEST_F(CdsTest, ArrayInsertAtTheBeginningMiddleAndEnd) {
    int_array_t array = {};
    ASSERT_TRUE(int_array_insert(&array, 0, 2));  // 2
    ASSERT_TRUE(int_array_insert(&array, 0, 0));  // 0 2
    ASSERT_TRUE(int_array_insert(&array, 1, 1));  // 0 1 2
    ASSERT_TRUE(int_array_insert(&array, 3, 3));  // 0 1 2 3
    ASSERT_TRUE(int_array_insert(&array, 2, 99)); // 0 1 99 2 3
    ASSERT_EQ(array.size, 5u);
    int expected[] = {0, 1, 99, 2, 3};
    for (size_t i = 0; i < 5; i++) {
        EXPECT_EQ(array.data[i], expected[i]);
    }
    int_array_drop(&array);
}

TEST_F(CdsTest, ArrayInsertFailureKeepsTheArray) {
    int_array_t array = {};
    for (int i = 0; i < 4; i++) {
        ASSERT_TRUE(int_array_add(&array, i));
    }
    cds_test_alloc_fail_after(0);
    EXPECT_FALSE(int_array_insert(&array, 1, 99));
    cds_test_alloc_reset();
    ASSERT_EQ(array.size, 4u);
    for (int i = 0; i < 4; i++) {
        EXPECT_EQ(array.data[i], i);
    }
    int_array_drop(&array);
}

TEST_F(CdsTest, ArrayRemoveKeepsTheOrderAndRunsTheDropHook) {
    tracked_array_t array = {};
    for (int id = 1; id <= 5; id++) {
        ASSERT_TRUE(tracked_array_add(&array, tracked{id}));
    }
    tracked_array_remove(&array, 1);
    EXPECT_EQ(cds_test_drop_count, 1u);
    EXPECT_EQ(cds_test_drop_id_sum, 2);
    ASSERT_EQ(array.size, 4u);
    int expected[] = {1, 3, 4, 5};
    for (size_t i = 0; i < 4; i++) {
        EXPECT_EQ(array.data[i].id, expected[i]);
    }
    tracked_array_remove(&array, 3); // the last one
    tracked_array_remove(&array, 0); // the first one
    EXPECT_EQ(array.size, 2u);
    EXPECT_EQ(array.data[0].id, 3);
    EXPECT_EQ(array.data[1].id, 4);
    EXPECT_EQ(cds_test_drop_id_sum, 2 + 5 + 1);
    tracked_array_drop(&array);
    EXPECT_EQ(cds_test_drop_count, 5u);
}

TEST_F(CdsTest, ArraySwapRemoveMovesTheLastElementIntoTheGap) {
    tracked_array_t array = {};
    for (int id = 1; id <= 4; id++) {
        ASSERT_TRUE(tracked_array_add(&array, tracked{id}));
    }
    tracked_array_swap_remove(&array, 0);
    ASSERT_EQ(array.size, 3u);
    EXPECT_EQ(array.data[0].id, 4);
    EXPECT_EQ(array.data[1].id, 2);
    EXPECT_EQ(array.data[2].id, 3);
    tracked_array_swap_remove(&array, 2); // the last element
    ASSERT_EQ(array.size, 2u);
    EXPECT_EQ(cds_test_drop_id_sum, 1 + 3);
    tracked_array_drop(&array);
}

TEST_F(CdsTest, ArrayPopReturnsTheElementWithoutDroppingIt) {
    tracked_array_t array = {};
    ASSERT_TRUE(tracked_array_add(&array, tracked{1}));
    ASSERT_TRUE(tracked_array_add(&array, tracked{2}));
    tracked out = {0};
    tracked_array_pop(&array, &out);
    EXPECT_EQ(out.id, 2);
    EXPECT_EQ(cds_test_drop_count, 0u) << "the caller owns the popped element";
    tracked_array_pop(&array, nullptr); // dropped
    EXPECT_EQ(cds_test_drop_count, 1u);
    EXPECT_EQ(cds_test_drop_id_sum, 1);
    EXPECT_EQ(array.size, 0u);
    tracked_array_drop(&array);
}

TEST_F(CdsTest, ArrayClearRunsTheDropHooksAndKeepsTheStorage) {
    tracked_array_t array = {};
    for (int id = 1; id <= 10; id++) {
        ASSERT_TRUE(tracked_array_add(&array, tracked{id}));
    }
    size_t capacity = array.capacity;
    tracked_array_clear(&array);
    EXPECT_EQ(array.size, 0u);
    EXPECT_EQ(array.capacity, capacity);
    EXPECT_EQ(cds_test_drop_count, 10u);
    EXPECT_EQ(cds_test_drop_id_sum, 55);
    ASSERT_TRUE(tracked_array_add(&array, tracked{11})); // reusable
    tracked_array_drop(&array);
    EXPECT_EQ(cds_test_drop_count, 11u);
}

TEST_F(CdsTest, ArrayDropReleasesEverythingAndTheArrayCanBeUsedAgain) {
    string_array_t array = {};
    for (int i = 0; i < 50; i++) {
        char * text = cds_test_strdup("element");
        ASSERT_NE(text, nullptr);
        ASSERT_TRUE(string_array_add(&array, text));
    }
    string_array_drop(&array);
    EXPECT_EQ(cds_test_drop_count, 50u);
    EXPECT_EQ(cds_test_alloc_live(), 0u);
    EXPECT_EQ(array.data, nullptr);
    EXPECT_EQ(array.size, 0u);
    EXPECT_EQ(array.capacity, 0u);
    char * text = cds_test_strdup("again");
    ASSERT_TRUE(string_array_add(&array, text));
    EXPECT_EQ(array.size, 1u);
    string_array_drop(&array);
}

TEST_F(CdsTest, ArrayShrinkToFit) {
    int_array_t array = {};
    EXPECT_TRUE(int_array_shrink_to_fit(&array)); // nothing allocated
    for (int i = 0; i < 5; i++) {
        ASSERT_TRUE(int_array_add(&array, i));
    }
    ASSERT_EQ(array.capacity, 8u);
    EXPECT_TRUE(int_array_shrink_to_fit(&array));
    EXPECT_EQ(array.capacity, 5u);
    for (int i = 0; i < 5; i++) {
        EXPECT_EQ(array.data[i], i);
    }
    EXPECT_TRUE(int_array_shrink_to_fit(&array)); // already as small as possible
    int_array_clear(&array);
    EXPECT_TRUE(int_array_shrink_to_fit(&array)); // nothing left: the storage is released
    EXPECT_EQ(array.data, nullptr);
    EXPECT_EQ(array.capacity, 0u);
    EXPECT_EQ(cds_test_alloc_live(), 0u);
}

TEST_F(CdsTest, ArrayShrinkToFitFailureKeepsTheArray) {
    int_array_t array = {};
    for (int i = 0; i < 5; i++) {
        ASSERT_TRUE(int_array_add(&array, i));
    }
    cds_test_alloc_fail_after(0);
    EXPECT_FALSE(int_array_shrink_to_fit(&array));
    cds_test_alloc_reset();
    EXPECT_EQ(array.capacity, 8u);
    EXPECT_EQ(array.size, 5u);
    EXPECT_EQ(array.data[4], 4);
    int_array_drop(&array);
}

TEST_F(CdsTest, ArrayMovingElementsNeverTouchesTheMemoryBehindTheEnd) {
    // With the exact capacity there is no slack: reading or writing one element too many is an error that the
    // address sanitizer detects (the memmove count of remove, insert and swap_remove)
    int_array_t array = {};
    for (int i = 0; i < 8; i++) {
        ASSERT_TRUE(int_array_add(&array, i));
    }
    ASSERT_TRUE(int_array_shrink_to_fit(&array));
    ASSERT_EQ(array.capacity, array.size);
    int_array_remove(&array, 0);
    ASSERT_TRUE(int_array_shrink_to_fit(&array));
    int_array_remove(&array, array.size - 1);
    ASSERT_TRUE(int_array_shrink_to_fit(&array));
    int_array_swap_remove(&array, 0);
    ASSERT_TRUE(int_array_shrink_to_fit(&array));
    EXPECT_EQ(array.size, 5u);
    int_array_drop(&array);
}

TEST_F(CdsTest, ArrayOfLargeElements) {
    big_array_t array = {};
    for (uint64_t i = 0; i < 300; i++) {
        big element = {};
        element.weight = static_cast<double>(i) * 0.5;
        std::snprintf(element.name, sizeof element.name, "element-%llu", static_cast<unsigned long long>(i));
        element.id = i;
        ASSERT_TRUE(big_array_add(&array, element));
    }
    big_array_remove(&array, 10);
    ASSERT_TRUE(big_array_insert(&array, 0, big{-1.0, "front", 12345}));
    ASSERT_EQ(array.size, 300u);
    EXPECT_EQ(array.data[0].id, 12345u);
    EXPECT_STREQ(array.data[0].name, "front");
    for (uint64_t i = 1; i < 300; i++) {
        uint64_t original = i - 1 < 10 ? i - 1 : i;
        ASSERT_EQ(array.data[i].id, original);
        ASSERT_EQ(array.data[i].weight, static_cast<double>(original) * 0.5);
    }
    big_array_drop(&array);
}

TEST_F(CdsTest, ArraysCanBeNested) {
    nested_array_t rows = {};
    for (int row = 0; row < 10; row++) {
        int_array_t inner = {};
        for (int i = 0; i <= row; i++) {
            ASSERT_TRUE(int_array_add(&inner, i));
        }
        ASSERT_TRUE(nested_array_add(&rows, inner));
    }
    nested_array_remove(&rows, 3); // the drop hook releases the removed row
    EXPECT_EQ(rows.size, 9u);
    EXPECT_EQ(rows.data[3].size, 5u);
    nested_array_pop(&rows, nullptr);
    EXPECT_EQ(rows.size, 8u);
    cds_drop(&rows); // generic drop of the outer array drops every inner array
    EXPECT_EQ(cds_test_alloc_live(), 0u);
}

TEST_F(CdsTest, ArrayOperationsSurviveEveryAllocationFailure) {
    ForEveryAllocationFailure([] {
        nested_array_t rows = {};
        for (int row = 0; row < 6; row++) {
            int_array_t inner = {};
            for (int i = 0; i < 10; i++) {
                (void)int_array_add(&inner, i); // may fail, the inner array just stays shorter
            }
            if (!nested_array_add(&rows, inner)) {
                int_array_drop(&inner); // not added: the caller still owns it
            }
        }
        if (rows.size > 2) {
            nested_array_remove(&rows, 1);
        }
        (void)nested_array_shrink_to_fit(&rows);
        (void)nested_array_reserve(&rows, 64);
        (void)nested_array_insert(&rows, 0, int_array_t{});
        nested_array_drop(&rows);
    });
}

TEST_F(CdsTest, ForeachVisitsTheElementsInOrderAndBreakWorks) {
    int_array_t array = {};
    for (int i = 1; i <= 10; i++) {
        ASSERT_TRUE(int_array_add(&array, i));
    }
    EXPECT_EQ(int_array_sum(&array), 55u);
    EXPECT_EQ(int_array_count_until(&array, 4), 4u);
    EXPECT_EQ(int_array_count_until(&array, 100), 10u);
    int_array_drop(&array);
    EXPECT_EQ(int_array_sum(&array), 0u);
}
