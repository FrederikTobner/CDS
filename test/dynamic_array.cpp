#include <algorithm>
#include <cstdint>
#include <cstring>
#include <random>
#include <vector>

#include "fixture.h"

class DynamicArray : public CdsTest {};

static std::vector<int> contents(int_array_t const & array) {
    return std::vector<int>(array.data, array.data + array.size);
}

static int_array_t arrayOf(std::initializer_list<int> values) {
    int_array_t array;
    int_array_init(&array);
    for (int value : values) {
        EXPECT_TRUE(int_array_add(&array, value));
    }
    return array;
}

TEST_F(DynamicArray, InitCreatesAnEmptyArrayWithoutAllocating) {
    int_array_t array;
    int_array_init(&array);
    EXPECT_EQ(array.data, nullptr);
    EXPECT_EQ(int_array_size(&array), 0u);
    EXPECT_EQ(int_array_capacity(&array), 0u);
    EXPECT_TRUE(int_array_empty(&array));
    EXPECT_EQ(cds_test_alloc_calls(), 0u);
    int_array_drop(&array);
}

TEST_F(DynamicArray, ZeroInitializedArrayIsValid) {
    int_array_t array = {};
    EXPECT_TRUE(int_array_add(&array, 7));
    EXPECT_EQ(contents(array), std::vector<int>({7}));
    int_array_drop(&array);
}

TEST_F(DynamicArray, AddAppendsInOrder) {
    int_array_t array;
    int_array_init(&array);
    for (int i = 0; i < 1000; i++) {
        ASSERT_TRUE(int_array_add(&array, i));
    }
    ASSERT_EQ(int_array_size(&array), 1000u);
    for (int i = 0; i < 1000; i++) {
        EXPECT_EQ(array.data[i], i);
    }
    int_array_drop(&array);
}

TEST_F(DynamicArray, CapacityStartsSmallAndDoubles) {
    int_array_t array;
    int_array_init(&array);
    std::vector<size_t> capacities;
    for (int i = 0; i < 20; i++) {
        ASSERT_TRUE(int_array_add(&array, i));
        if (capacities.empty() || capacities.back() != int_array_capacity(&array)) {
            capacities.push_back(int_array_capacity(&array));
        }
    }
    EXPECT_EQ(capacities, std::vector<size_t>({4, 8, 16, 32}));
    int_array_drop(&array);
}

TEST_F(DynamicArray, ReserveMakesRoomWithoutFurtherAllocations) {
    int_array_t array;
    int_array_init(&array);
    ASSERT_TRUE(int_array_reserve(&array, 100));
    EXPECT_EQ(int_array_capacity(&array), 100u);
    size_t calls = cds_test_alloc_calls();
    for (int i = 0; i < 100; i++) {
        ASSERT_TRUE(int_array_add(&array, i));
    }
    EXPECT_EQ(cds_test_alloc_calls(), calls);
    int_array_drop(&array);
}

TEST_F(DynamicArray, ReserveNeverShrinks) {
    int_array_t array = arrayOf({1, 2, 3, 4, 5});
    size_t capacity = int_array_capacity(&array);
    EXPECT_TRUE(int_array_reserve(&array, 1));
    EXPECT_EQ(int_array_capacity(&array), capacity);
    int_array_drop(&array);
}

TEST_F(DynamicArray, ReserveFailsIfTheSizeOverflows) {
    int_array_t array = arrayOf({1, 2, 3});
    EXPECT_FALSE(int_array_reserve(&array, SIZE_MAX));
    EXPECT_FALSE(int_array_reserve(&array, SIZE_MAX / sizeof(int) + 1));
    EXPECT_EQ(contents(array), std::vector<int>({1, 2, 3}));
    int_array_drop(&array);
}

TEST_F(DynamicArray, ShrinkToFitReleasesUnusedStorage) {
    int_array_t array = arrayOf({1, 2, 3, 4, 5});
    ASSERT_GT(int_array_capacity(&array), array.size);
    EXPECT_TRUE(int_array_shrink_to_fit(&array));
    EXPECT_EQ(int_array_capacity(&array), 5u);
    EXPECT_EQ(contents(array), std::vector<int>({1, 2, 3, 4, 5}));
    size_t calls = cds_test_alloc_calls();
    EXPECT_TRUE(int_array_shrink_to_fit(&array)); /* already tight: nothing to do */
    EXPECT_EQ(cds_test_alloc_calls(), calls);
    int_array_drop(&array);
}

TEST_F(DynamicArray, ShrinkToFitOfAnEmptyArrayFreesTheStorage) {
    int_array_t array = arrayOf({1, 2, 3});
    int_array_clear(&array);
    EXPECT_TRUE(int_array_shrink_to_fit(&array));
    EXPECT_EQ(array.data, nullptr);
    EXPECT_EQ(int_array_capacity(&array), 0u);
    EXPECT_EQ(cds_test_alloc_live(), 0u);
}

TEST_F(DynamicArray, AddAllCopiesTheElements) {
    int_array_t array = arrayOf({1});
    int values[] = {2, 3, 4, 5, 6};
    ASSERT_TRUE(int_array_add_all(&array, values, 5));
    EXPECT_EQ(contents(array), std::vector<int>({1, 2, 3, 4, 5, 6}));
    int_array_drop(&array);
}

TEST_F(DynamicArray, AddAllOfNothingSucceedsWithoutAllocating) {
    int_array_t array;
    int_array_init(&array);
    EXPECT_TRUE(int_array_add_all(&array, nullptr, 0));
    EXPECT_EQ(cds_test_alloc_calls(), 0u);
    EXPECT_EQ(array.data, nullptr);
}

TEST_F(DynamicArray, AddAllFailsIfTheSizeOverflows) {
    int_array_t array = arrayOf({1, 2});
    int value = 0;
    EXPECT_FALSE(int_array_add_all(&array, &value, SIZE_MAX));         /* size + count overflows */
    EXPECT_FALSE(int_array_add_all(&array, &value, SIZE_MAX / 2 + 1)); /* the byte size overflows */
    EXPECT_EQ(contents(array), std::vector<int>({1, 2}));
    int_array_drop(&array);
}

TEST_F(DynamicArray, InsertShiftsTheFollowingElements) {
    int_array_t array = arrayOf({2, 4});
    ASSERT_TRUE(int_array_insert(&array, 0, 1));
    ASSERT_TRUE(int_array_insert(&array, 2, 3));
    ASSERT_TRUE(int_array_insert(&array, 4, 5)); /* index == size appends */
    EXPECT_EQ(contents(array), std::vector<int>({1, 2, 3, 4, 5}));
    int_array_drop(&array);
}

TEST_F(DynamicArray, InsertIntoAnEmptyArray) {
    int_array_t array;
    int_array_init(&array);
    ASSERT_TRUE(int_array_insert(&array, 0, 9));
    EXPECT_EQ(contents(array), std::vector<int>({9}));
    int_array_drop(&array);
}

TEST_F(DynamicArray, InsertBehindTheEndFails) {
    int_array_t array = arrayOf({1, 2});
    EXPECT_FALSE(int_array_insert(&array, 3, 9));
    EXPECT_EQ(contents(array), std::vector<int>({1, 2}));
    int_array_drop(&array);
}

TEST_F(DynamicArray, RemoveKeepsTheOrder) {
    int_array_t array = arrayOf({1, 2, 3, 4, 5});
    ASSERT_TRUE(int_array_remove(&array, 2));
    EXPECT_EQ(contents(array), std::vector<int>({1, 2, 4, 5}));
    ASSERT_TRUE(int_array_remove(&array, 0));
    ASSERT_TRUE(int_array_remove(&array, 2));
    EXPECT_EQ(contents(array), std::vector<int>({2, 4}));
    int_array_drop(&array);
}

TEST_F(DynamicArray, MovingElementsNeverTouchesMemoryBehindTheEnd) {
    /* The storage is exactly as big as the array: an off by one in the number of moved elements reads or writes
       behind the allocation, which the address sanitizer reports */
    for (size_t index : {0u, 2u, 4u}) {
        int_array_t array = {};
        ASSERT_TRUE(int_array_reserve(&array, 5));
        for (int i = 0; i < 5; i++) {
            ASSERT_TRUE(int_array_add(&array, i));
        }
        ASSERT_EQ(array.size, array.capacity);
        ASSERT_TRUE(int_array_remove(&array, index));
        EXPECT_EQ(array.size, 4u);
        int_array_drop(&array);
    }
    for (size_t index : {0u, 2u, 5u}) {
        int_array_t array = {};
        ASSERT_TRUE(int_array_reserve(&array, 6));
        for (int i = 0; i < 5; i++) {
            ASSERT_TRUE(int_array_add(&array, i));
        }
        ASSERT_TRUE(int_array_insert(&array, index, 99)); /* fills the storage exactly */
        EXPECT_EQ(array.size, array.capacity);
        EXPECT_EQ(array.data[index], 99);
        int_array_drop(&array);
    }
}

TEST_F(DynamicArray, RemoveWithAnInvalidIndexFails) {
    int_array_t array = arrayOf({1, 2});
    EXPECT_FALSE(int_array_remove(&array, 2));
    EXPECT_FALSE(int_array_remove(&array, SIZE_MAX));
    EXPECT_FALSE(int_array_swap_remove(&array, 2));
    EXPECT_EQ(contents(array), std::vector<int>({1, 2}));
    int_array_drop(&array);
}

TEST_F(DynamicArray, SwapRemoveMovesTheLastElementIntoTheGap) {
    int_array_t array = arrayOf({1, 2, 3, 4, 5});
    ASSERT_TRUE(int_array_swap_remove(&array, 1));
    EXPECT_EQ(contents(array), std::vector<int>({1, 5, 3, 4}));
    ASSERT_TRUE(int_array_swap_remove(&array, 3)); /* the last element */
    EXPECT_EQ(contents(array), std::vector<int>({1, 5, 3}));
    ASSERT_TRUE(int_array_swap_remove(&array, 0));
    ASSERT_TRUE(int_array_swap_remove(&array, 0));
    ASSERT_TRUE(int_array_swap_remove(&array, 0));
    EXPECT_TRUE(int_array_empty(&array));
    int_array_drop(&array);
}

TEST_F(DynamicArray, PopMovesTheLastElementOut) {
    int_array_t array = arrayOf({1, 2, 3});
    int popped = 0;
    ASSERT_TRUE(int_array_pop(&array, &popped));
    EXPECT_EQ(popped, 3);
    ASSERT_TRUE(int_array_pop(&array, nullptr));
    EXPECT_EQ(contents(array), std::vector<int>({1}));
    ASSERT_TRUE(int_array_pop(&array, &popped));
    EXPECT_FALSE(int_array_pop(&array, &popped));
    EXPECT_FALSE(int_array_pop(&array, nullptr));
    int_array_drop(&array);
}

TEST_F(DynamicArray, GetFirstAndLastReturnNullInsteadOfFailingHard) {
    int_array_t array;
    int_array_init(&array);
    EXPECT_EQ(int_array_get(&array, 0), nullptr);
    EXPECT_EQ(int_array_first(&array), nullptr);
    EXPECT_EQ(int_array_last(&array), nullptr);
    ASSERT_TRUE(int_array_add(&array, 10));
    ASSERT_TRUE(int_array_add(&array, 20));
    ASSERT_TRUE(int_array_add(&array, 30));
    EXPECT_EQ(*int_array_get(&array, 1), 20);
    EXPECT_EQ(int_array_get(&array, 3), nullptr);
    EXPECT_EQ(int_array_get(&array, SIZE_MAX), nullptr);
    EXPECT_EQ(*int_array_first(&array), 10);
    EXPECT_EQ(*int_array_last(&array), 30);
    *int_array_get(&array, 1) = 21; /* the pointer is writable */
    EXPECT_EQ(array.data[1], 21);
    int_array_drop(&array);
}

TEST_F(DynamicArray, ClearKeepsTheStorage) {
    int_array_t array = arrayOf({1, 2, 3});
    size_t capacity = int_array_capacity(&array);
    int_array_clear(&array);
    EXPECT_EQ(int_array_size(&array), 0u);
    EXPECT_EQ(int_array_capacity(&array), capacity);
    size_t calls = cds_test_alloc_calls();
    ASSERT_TRUE(int_array_add(&array, 4));
    EXPECT_EQ(cds_test_alloc_calls(), calls);
    int_array_drop(&array);
}

TEST_F(DynamicArray, DropFreesEverythingAndLeavesAnUsableArray) {
    int_array_t array = arrayOf({1, 2, 3});
    int_array_drop(&array);
    EXPECT_EQ(cds_test_alloc_live(), 0u);
    EXPECT_EQ(array.data, nullptr);
    EXPECT_EQ(array.size, 0u);
    EXPECT_EQ(array.capacity, 0u);
    ASSERT_TRUE(int_array_add(&array, 5));
    int_array_drop(&array);
    int_array_drop(&array); /* dropping twice is fine */
}

TEST_F(DynamicArray, IndexOfAndContains) {
    int_array_t array = arrayOf({5, 6, 7, 6});
    EXPECT_EQ(int_array_index_of(&array, 6), 1u);
    EXPECT_EQ(int_array_index_of(&array, 5), 0u);
    EXPECT_EQ(int_array_index_of(&array, 8), CDS_NOT_FOUND);
    EXPECT_TRUE(int_array_contains(&array, 7));
    EXPECT_FALSE(int_array_contains(&array, 8));
    int_array_clear(&array);
    EXPECT_FALSE(int_array_contains(&array, 5));
    int_array_drop(&array);
}

TEST_F(DynamicArray, SortOrdersTheElements) {
    std::mt19937 random(1234);
    std::vector<int> expected;
    int_array_t array;
    int_array_init(&array);
    for (int i = 0; i < 500; i++) {
        int value = static_cast<int>(random() % 100) - 50;
        expected.push_back(value);
        ASSERT_TRUE(int_array_add(&array, value));
    }
    int_array_sort(&array);
    std::sort(expected.begin(), expected.end());
    EXPECT_EQ(contents(array), expected);
    int_array_drop(&array);
}

TEST_F(DynamicArray, SortHandlesTrivialArrays) {
    int_array_t array;
    int_array_init(&array);
    int_array_sort(&array); /* empty, no storage */
    ASSERT_TRUE(int_array_add(&array, 1));
    int_array_sort(&array);
    EXPECT_EQ(contents(array), std::vector<int>({1}));
    int_array_drop(&array);
}

TEST_F(DynamicArray, IterationVisitsTheElementsInOrder) {
    int_array_t array = arrayOf({1, 2, 3});
    std::vector<int> seen;
    for (int_array_iter_t it = int_array_iter(&array); int_array_next(&it);) {
        seen.push_back(*it.ref);
    }
    EXPECT_EQ(seen, std::vector<int>({1, 2, 3}));
    int_array_drop(&array);
}

TEST_F(DynamicArray, IterationOfAnEmptyArrayEndsImmediately) {
    int_array_t array;
    int_array_init(&array);
    int_array_iter_t it = int_array_iter(&array);
    EXPECT_FALSE(int_array_next(&it));
    EXPECT_FALSE(int_array_next(&it)); /* and stays at the end */
}

TEST_F(DynamicArray, IterationAllowsToModifyTheElements) {
    int_array_t array = arrayOf({1, 2, 3});
    for (int_array_iter_t it = int_array_iter(&array); int_array_next(&it);) {
        *it.ref *= 10;
    }
    EXPECT_EQ(contents(array), std::vector<int>({10, 20, 30}));
    int_array_drop(&array);
}

TEST_F(DynamicArray, ElementsBiggerThanAWordAreMovedCorrectly) {
    point_array_t array;
    point_array_init(&array);
    for (int i = 0; i < 10; i++) {
        ASSERT_TRUE(point_array_add(&array, point_t{i, -i}));
    }
    ASSERT_TRUE(point_array_insert(&array, 5, point_t{100, 200}));
    ASSERT_TRUE(point_array_remove(&array, 0));
    EXPECT_TRUE(point_equal(*point_array_get(&array, 4), point_t{100, 200}));
    EXPECT_TRUE(point_equal(*point_array_get(&array, 5), point_t{5, -5}));
    EXPECT_TRUE(point_equal(*point_array_last(&array), point_t{9, -9}));
    EXPECT_TRUE(point_array_contains(&array, point_t{3, -3}));
    EXPECT_FALSE(point_array_contains(&array, point_t{3, 3}));
    point_array_drop(&array);
}

TEST_F(DynamicArray, DropHookIsCalledOncePerElementThatLeavesTheArray) {
    counted_array_t array;
    counted_array_init(&array);
    for (int i = 0; i < 10; i++) {
        ASSERT_TRUE(counted_array_add(&array, i));
    }
    ASSERT_TRUE(counted_array_remove(&array, 0));
    EXPECT_EQ(cds_test_drop_count, 1);
    ASSERT_TRUE(counted_array_swap_remove(&array, 0));
    EXPECT_EQ(cds_test_drop_count, 2);
    ASSERT_TRUE(counted_array_pop(&array, nullptr));
    EXPECT_EQ(cds_test_drop_count, 3);
    int moved;
    ASSERT_TRUE(counted_array_pop(&array, &moved)); /* ownership moves to the caller, no drop */
    EXPECT_EQ(cds_test_drop_count, 3);
    EXPECT_FALSE(counted_array_remove(&array, 99)); /* nothing removed, nothing dropped */
    EXPECT_EQ(cds_test_drop_count, 3);
    counted_array_clear(&array); /* the 6 that are left */
    EXPECT_EQ(cds_test_drop_count, 9);
    ASSERT_TRUE(counted_array_add(&array, 1));
    counted_array_drop(&array);
    EXPECT_EQ(cds_test_drop_count, 10);
}

TEST_F(DynamicArray, ElementsThatOwnMemoryAreReleased) {
    string_array_t array;
    string_array_init(&array);
    for (int i = 0; i < 50; i++) {
        char * text = static_cast<char *>(cds_test_malloc(16));
        ASSERT_NE(text, nullptr);
        snprintf(text, 16, "text %d", i);
        ASSERT_TRUE(string_array_add(&array, text));
    }
    ASSERT_TRUE(string_array_remove(&array, 10));
    ASSERT_TRUE(string_array_swap_remove(&array, 0));
    ASSERT_TRUE(string_array_pop(&array, nullptr));
    char * moved = nullptr;
    ASSERT_TRUE(string_array_pop(&array, &moved));
    EXPECT_STREQ(moved, "text 47"); /* 49 was swapped to the front, 48 was dropped by pop */
    cds_test_free(moved);
    string_array_drop(&array); /* the fixture checks that nothing is left */
}

TEST_F(DynamicArray, ArraysCanContainArrays) {
    array_array_t outer;
    array_array_init(&outer);
    for (int i = 0; i < 10; i++) {
        int_array_t inner;
        int_array_init(&inner);
        for (int j = 0; j <= i; j++) {
            ASSERT_TRUE(int_array_add(&inner, j));
        }
        ASSERT_TRUE(array_array_add(&outer, inner));
    }
    EXPECT_EQ(array_array_get(&outer, 9)->size, 10u);
    ASSERT_TRUE(array_array_remove(&outer, 0));
    ASSERT_TRUE(array_array_swap_remove(&outer, 0));
    array_array_drop(&outer);
}

TEST_F(DynamicArray, AddIsAtomicWhenTheAllocationFails) {
    ForEveryAllocationFailure([] {
        int_array_t array;
        int_array_init(&array);
        size_t added = 0;
        for (int i = 0; i < 40; i++) {
            if (int_array_add(&array, i)) {
                added++;
            } else {
                EXPECT_EQ(array.size, added) << "a failed add changed the array";
                if (added > 0) {
                    EXPECT_EQ(array.data[added - 1], static_cast<int>(added) - 1);
                }
                break;
            }
        }
        int_array_drop(&array);
    });
}

TEST_F(DynamicArray, EveryOperationThatAllocatesFailsCleanly) {
    ForEveryAllocationFailure([] {
        int_array_t array = {};
        int values[] = {1, 2, 3, 4, 5, 6, 7, 8, 9};
        bool ok = int_array_reserve(&array, 3) && int_array_add_all(&array, values, 3) &&
                  int_array_insert(&array, 1, 99) && int_array_add_all(&array, values, 9);
        if (!ok) {
            EXPECT_LE(array.size, array.capacity);
            if (array.size > 0) {
                EXPECT_EQ(array.data[0], 1);
            }
        } else {
            EXPECT_EQ(array.size, 13u);
            EXPECT_EQ(array.data[1], 99);
            EXPECT_TRUE(int_array_shrink_to_fit(&array) || array.size == 13u);
            EXPECT_EQ(array.data[12], 9);
        }
        int_array_drop(&array);
    });
}

TEST_F(DynamicArray, ShrinkToFitKeepsAValidArrayIfItFails) {
    int_array_t array = arrayOf({1, 2, 3, 4, 5});
    cds_test_alloc_fail_after(0);
    EXPECT_FALSE(int_array_shrink_to_fit(&array));
    cds_test_alloc_reset();
    EXPECT_EQ(contents(array), std::vector<int>({1, 2, 3, 4, 5}));
    EXPECT_GE(int_array_capacity(&array), 5u);
    int_array_drop(&array);
}

TEST_F(DynamicArray, InsertLeavesTheArrayUnchangedIfItFails) {
    int_array_t array = arrayOf({1, 2, 3, 4});
    ASSERT_EQ(int_array_capacity(&array), 4u); /* the next insert has to grow */
    cds_test_alloc_fail_after(0);
    EXPECT_FALSE(int_array_insert(&array, 1, 9));
    cds_test_alloc_reset();
    EXPECT_EQ(contents(array), std::vector<int>({1, 2, 3, 4}));
    int_array_drop(&array);
}
