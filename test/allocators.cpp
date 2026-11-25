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

// The three ways to configure the allocator behave the same, apart from which hooks they use
#include <cstdio>
#include <string>

#include "allocator_modes.h"
#include "fixture.h"

#define MODE_TRAITS(PFX, NAME, COUNTS_ALLOCATIONS, HAS_CALLOC, HAS_REALLOC) \
    struct NAME {                                                           \
        using ints = PFX##_ints_t;                                          \
        using words = PFX##_words_t;                                        \
        using lists = PFX##_lists_t;                                        \
        static constexpr bool countsAllocations = COUNTS_ALLOCATIONS;       \
        static constexpr bool usesCalloc = HAS_CALLOC;                      \
        static constexpr bool usesRealloc = HAS_REALLOC;                    \
        static bool add(ints * a, int v) {                                  \
            return PFX##_ints_add(a, v);                                    \
        }                                                                   \
        static bool insert(ints * a, size_t i, int v) {                     \
            return PFX##_ints_insert(a, i, v);                              \
        }                                                                   \
        static void remove(ints * a, size_t i) {                            \
            PFX##_ints_remove(a, i);                                        \
        }                                                                   \
        static bool shrink(ints * a) {                                      \
            return PFX##_ints_shrink_to_fit(a);                             \
        }                                                                   \
        static void drop(ints * a) {                                        \
            PFX##_ints_drop(a);                                             \
        }                                                                   \
        static cds_status_t insert(words * m, char const * k, int v) {      \
            return PFX##_words_insert(m, k, v);                             \
        }                                                                   \
        static int * find(words * m, char const * k) {                      \
            return PFX##_words_find(m, k);                                  \
        }                                                                   \
        static bool remove(words * m, char const * k) {                     \
            return PFX##_words_remove(m, k);                                \
        }                                                                   \
        static bool reserve(words * m, size_t n) {                          \
            return PFX##_words_reserve(m, n);                               \
        }                                                                   \
        static void drop(words * m) {                                       \
            PFX##_words_drop(m);                                            \
        }                                                                   \
        static ints * getOrInsert(lists * m, char const * k) {              \
            return PFX##_lists_get_or_insert(m, k);                         \
        }                                                                   \
        static ints * find(lists * m, char const * k) {                     \
            return PFX##_lists_find(m, k);                                  \
        }                                                                   \
        static void drop(lists * m) {                                       \
            PFX##_lists_drop(m);                                            \
        }                                                                   \
    }

MODE_TRAITS(full, FullMode, true, true, true);
MODE_TRAITS(minimal, MinimalMode, true, false, false);
MODE_TRAITS(libc, LibcMode, false, false, false);

template <typename Mode> class AllocatorModeTest : public ::testing::Test {
  protected:
    void SetUp() override {
        cds_test_alloc_forget();
    }

    void TearDown() override {
        cds_test_alloc_reset();
        if (Mode::countsAllocations) {
            EXPECT_EQ(cds_test_alloc_live(), 0u) << "memory was leaked";
            EXPECT_EQ(cds_test_free_null_calls(), 0u) << "NULL was passed to CDS_FREE";
        }
    }
};

using Modes = ::testing::Types<FullMode, MinimalMode, LibcMode>;
TYPED_TEST_SUITE(AllocatorModeTest, Modes);

TYPED_TEST(AllocatorModeTest, ArrayKeepsItsElementsWhileGrowingAndShrinking) {
    typename TypeParam::ints array = {};
    for (int i = 0; i < 5000; i++) {
        ASSERT_TRUE(TypeParam::add(&array, i));
    }
    ASSERT_TRUE(TypeParam::insert(&array, 0, -1));
    TypeParam::remove(&array, 1);
    ASSERT_EQ(array.size, 5000u);
    ASSERT_EQ(array.data[0], -1);
    for (int i = 1; i < 5000; i++) {
        ASSERT_EQ(array.data[i], i);
    }
    ASSERT_TRUE(TypeParam::shrink(&array));
    EXPECT_EQ(array.capacity, 5000u);
    EXPECT_EQ(array.data[4999], 4999);
    TypeParam::drop(&array);
    EXPECT_EQ(array.data, nullptr);
}

TYPED_TEST(AllocatorModeTest, MapKeepsItsEntriesWhileGrowingAndRemoving) {
    typename TypeParam::words map = {};
    for (int i = 0; i < 3000; i++) {
        std::string key = "word" + std::to_string(i);
        ASSERT_EQ(TypeParam::insert(&map, key.c_str(), i), CDS_STATUS_INSERTED);
    }
    for (int i = 0; i < 3000; i += 2) {
        ASSERT_TRUE(TypeParam::remove(&map, ("word" + std::to_string(i)).c_str()));
    }
    ASSERT_EQ(map.size, 1500u);
    for (int i = 0; i < 3000; i++) {
        int * value = TypeParam::find(&map, ("word" + std::to_string(i)).c_str());
        ASSERT_EQ(value != nullptr, i % 2 == 1) << i;
        if (value) {
            ASSERT_EQ(*value, i);
        }
    }
    ASSERT_TRUE(TypeParam::reserve(&map, 10000));
    EXPECT_EQ(*TypeParam::find(&map, "word1"), 1) << "the entries survive a reserve";
    TypeParam::drop(&map);
}

TYPED_TEST(AllocatorModeTest, MapOfArrays) {
    typename TypeParam::lists map = {};
    for (int i = 0; i < 400; i++) {
        std::string key = "list" + std::to_string(i % 40);
        auto * list = TypeParam::getOrInsert(&map, key.c_str());
        ASSERT_NE(list, nullptr);
        ASSERT_TRUE(TypeParam::add(list, i));
    }
    ASSERT_EQ(map.size, 40u);
    EXPECT_EQ(TypeParam::find(&map, "list7")->size, 10u);
    EXPECT_EQ(TypeParam::find(&map, "list7")->data[3], 7 + 3 * 40);
    TypeParam::drop(&map);
}

TYPED_TEST(AllocatorModeTest, EveryAllocationCanFailWithoutLeaksOrBrokenContainers) {
    if (!TypeParam::countsAllocations) {
        GTEST_SKIP() << "the plain allocator can't be told to fail";
    }
    ForEveryAllocationFailure([] {
        typename TypeParam::lists map = {};
        for (int i = 0; i < 30; i++) {
            std::string key = "list" + std::to_string(i % 7);
            auto * list = TypeParam::getOrInsert(&map, key.c_str());
            if (list) {
                (void)TypeParam::add(list, i);
            }
        }
        TypeParam::drop(&map);
        typename TypeParam::ints array = {};
        for (int i = 0; i < 20; i++) {
            (void)TypeParam::add(&array, i);
        }
        (void)TypeParam::shrink(&array);
        TypeParam::drop(&array);
    });
}

TYPED_TEST(AllocatorModeTest, OnlyTheConfiguredHooksAreUsed) {
    if (!TypeParam::countsAllocations) {
        GTEST_SKIP() << "the plain allocator can't be observed";
    }
    typename TypeParam::words map = {};
    typename TypeParam::ints array = {};
    for (int i = 0; i < 100; i++) {
        ASSERT_TRUE(TypeParam::add(&array, i));
        ASSERT_NE(TypeParam::insert(&map, ("w" + std::to_string(i)).c_str(), i), CDS_STATUS_ERROR);
    }
    EXPECT_EQ(cds_test_calloc_calls() > 0, TypeParam::usesCalloc) << "calloc is only used if it was configured";
    EXPECT_EQ(cds_test_realloc_calls() > 0, TypeParam::usesRealloc) << "realloc is only used if it was configured";
    TypeParam::drop(&map);
    TypeParam::drop(&array);
}
