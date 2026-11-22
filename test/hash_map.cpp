#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "fixture.h"

class HashMap : public CdsTest {};

static std::string keyOf(int i) {
    return "key" + std::to_string(i);
}

static bool powerOfTwo(size_t value) {
    return value != 0 && (value & (value - 1)) == 0;
}

/* ---------------------------------------------------------------- basics */

TEST_F(HashMap, InitCreatesAnEmptyMapWithoutAllocating) {
    str_int_map_t map;
    str_int_map_init(&map);
    EXPECT_EQ(str_int_map_size(&map), 0u);
    EXPECT_EQ(str_int_map_capacity(&map), 0u);
    EXPECT_TRUE(str_int_map_empty(&map));
    EXPECT_EQ(cds_test_alloc_calls(), 0u);
    str_int_map_drop(&map);
}

TEST_F(HashMap, LookupsInAnEmptyMapFindNothing) {
    str_int_map_t map = {};
    EXPECT_EQ(str_int_map_get(&map, "a"), nullptr);
    EXPECT_FALSE(str_int_map_contains(&map, "a"));
    EXPECT_FALSE(str_int_map_remove(&map, "a"));
    str_int_map_iter_t it = str_int_map_iter(&map);
    EXPECT_FALSE(str_int_map_next(&it));
    str_int_map_clear(&map);
    str_int_map_drop(&map);
    EXPECT_EQ(cds_test_alloc_calls(), 0u);
}

TEST_F(HashMap, InsertAddsAnEntryThatCanBeFound) {
    str_int_map_t map;
    str_int_map_init(&map);
    EXPECT_EQ(str_int_map_insert(&map, "loop", 0x200), CDS_STATUS_INSERTED);
    ASSERT_NE(str_int_map_get(&map, "loop"), nullptr);
    EXPECT_EQ(*str_int_map_get(&map, "loop"), 0x200);
    EXPECT_TRUE(str_int_map_contains(&map, "loop"));
    EXPECT_FALSE(str_int_map_contains(&map, "pool"));
    EXPECT_EQ(str_int_map_get(&map, "pool"), nullptr);
    EXPECT_EQ(str_int_map_size(&map), 1u);
    str_int_map_drop(&map);
}

TEST_F(HashMap, InsertOfAnExistingKeyChangesNothing) {
    str_int_map_t map;
    str_int_map_init(&map);
    ASSERT_EQ(str_int_map_insert(&map, "loop", 1), CDS_STATUS_INSERTED);
    EXPECT_EQ(str_int_map_insert(&map, "loop", 2), CDS_STATUS_EXISTING);
    EXPECT_EQ(*str_int_map_get(&map, "loop"), 1);
    EXPECT_EQ(str_int_map_size(&map), 1u);
    str_int_map_drop(&map);
}

TEST_F(HashMap, TheMapKeepsItsOwnCopyOfAStringKey) {
    str_int_map_t map;
    str_int_map_init(&map);
    char buffer[16] = "label";
    ASSERT_EQ(str_int_map_insert(&map, buffer, 5), CDS_STATUS_INSERTED);
    std::snprintf(buffer, sizeof buffer, "garbage");
    EXPECT_TRUE(str_int_map_contains(&map, "label"));
    EXPECT_FALSE(str_int_map_contains(&map, "garbage"));
    str_int_map_drop(&map);
}

TEST_F(HashMap, ZeroInitializedMapIsValid) {
    u32_map_t map = {};
    EXPECT_EQ(u32_map_insert(&map, 0, 1), CDS_STATUS_INSERTED);
    EXPECT_EQ(*u32_map_get(&map, 0), 1u);
    u32_map_drop(&map);
}

TEST_F(HashMap, ValuesCanBeModifiedThroughTheReturnedPointer) {
    str_int_map_t map = {};
    ASSERT_EQ(str_int_map_insert(&map, "a", 1), CDS_STATUS_INSERTED);
    *str_int_map_get(&map, "a") = 42;
    EXPECT_EQ(*str_int_map_get(&map, "a"), 42);
    str_int_map_drop(&map);
}

TEST_F(HashMap, EmptyStringIsAValidKey) {
    str_int_map_t map = {};
    ASSERT_EQ(str_int_map_insert(&map, "", 7), CDS_STATUS_INSERTED);
    EXPECT_EQ(*str_int_map_get(&map, ""), 7);
    str_int_map_drop(&map);
}

TEST_F(HashMap, KeysThatOnlyDifferAtTheEndAreDifferentKeys) {
    str_int_map_t map = {};
    std::string common(5000, 'x'); /* much longer than any fixed key length limit */
    ASSERT_EQ(str_int_map_insert(&map, (common + "1").c_str(), 1), CDS_STATUS_INSERTED);
    ASSERT_EQ(str_int_map_insert(&map, (common + "2").c_str(), 2), CDS_STATUS_INSERTED);
    EXPECT_EQ(*str_int_map_get(&map, (common + "1").c_str()), 1);
    EXPECT_EQ(*str_int_map_get(&map, (common + "2").c_str()), 2);
    str_int_map_drop(&map);
}

/* ---------------------------------------------------------------- growth */

TEST_F(HashMap, ManyEntriesCanBeInsertedAndFound) {
    str_int_map_t map = {};
    for (int i = 0; i < 10000; i++) {
        ASSERT_EQ(str_int_map_insert(&map, keyOf(i).c_str(), i), CDS_STATUS_INSERTED) << i;
    }
    ASSERT_EQ(str_int_map_size(&map), 10000u);
    for (int i = 0; i < 10000; i++) {
        int * value = str_int_map_get(&map, keyOf(i).c_str());
        ASSERT_NE(value, nullptr) << i;
        EXPECT_EQ(*value, i);
    }
    EXPECT_EQ(str_int_map_get(&map, keyOf(10000).c_str()), nullptr);
    str_int_map_drop(&map);
}

TEST_F(HashMap, CapacityIsAPowerOfTwoAndTheLoadFactorStaysBelowThreeQuarters) {
    u32_map_t map = {};
    for (uint32_t i = 0; i < 5000; i++) {
        ASSERT_EQ(u32_map_insert(&map, i, i), CDS_STATUS_INSERTED);
        ASSERT_TRUE(powerOfTwo(u32_map_capacity(&map)));
        ASSERT_LE(map.occupied * 4, u32_map_capacity(&map) * 3);
    }
    u32_map_drop(&map);
}

TEST_F(HashMap, FirstAllocationUsesTheConfiguredInitialCapacity) {
    identity_map_t map = {};
    ASSERT_EQ(identity_map_insert(&map, 1, 1), CDS_STATUS_INSERTED);
    EXPECT_EQ(identity_map_capacity(&map), 4u);
    u32_map_t other = {};
    ASSERT_EQ(u32_map_insert(&other, 1, 1), CDS_STATUS_INSERTED);
    EXPECT_EQ(u32_map_capacity(&other), 8u); /* the default */
    identity_map_drop(&map);
    u32_map_drop(&other);
}

TEST_F(HashMap, IntegerKeysOfAllSizesWork) {
    u32_map_t small = {};
    u64_map_t big = {};
    for (uint32_t i = 0; i < 2000; i++) {
        ASSERT_EQ(u32_map_insert(&small, i * 7919u, i), CDS_STATUS_INSERTED);
        ASSERT_EQ(u64_map_insert(&big, (static_cast<uint64_t>(i) << 40) | (i + 1), i), CDS_STATUS_INSERTED);
    }
    ASSERT_EQ(u64_map_insert(&big, 0, 5), CDS_STATUS_INSERTED); /* zero is a key like any other */
    ASSERT_EQ(u64_map_insert(&big, UINT64_MAX, 6), CDS_STATUS_INSERTED);
    for (uint32_t i = 0; i < 2000; i++) {
        ASSERT_EQ(*u32_map_get(&small, i * 7919u), i);
        ASSERT_EQ(*u64_map_get(&big, (static_cast<uint64_t>(i) << 40) | (i + 1)), i);
    }
    EXPECT_EQ(*u64_map_get(&big, UINT64_MAX), 6u);
    u32_map_drop(&small);
    u64_map_drop(&big);
}

TEST_F(HashMap, AWeakHashFunctionStillWorksBecauseTheMapMixesTheBits) {
    identity_map_t map = {};
    for (uint64_t i = 0; i < 3000; i++) {
        ASSERT_EQ(identity_map_insert(&map, i << 20, i), CDS_STATUS_INSERTED); /* all low bits equal */
    }
    for (uint64_t i = 0; i < 3000; i++) {
        ASSERT_EQ(*identity_map_get(&map, i << 20), i);
    }
    identity_map_drop(&map);
}

TEST_F(HashMap, StructKeysUseTheirOwnHashAndEquality) {
    point_map_t map = {};
    for (int x = 0; x < 30; x++) {
        for (int y = 0; y < 30; y++) {
            ASSERT_EQ(point_map_insert(&map, point_t{x, y}, x * 100 + y), CDS_STATUS_INSERTED);
        }
    }
    EXPECT_EQ(*point_map_get(&map, point_t{12, 7}), 1207);
    EXPECT_EQ(point_map_get(&map, point_t{30, 0}), nullptr);
    EXPECT_EQ(point_map_size(&map), 900u);
    point_map_drop(&map);
}

/* ---------------------------------------------------------------- remove */

TEST_F(HashMap, RemoveDeletesTheEntry) {
    str_int_map_t map = {};
    ASSERT_EQ(str_int_map_insert(&map, "a", 1), CDS_STATUS_INSERTED);
    ASSERT_EQ(str_int_map_insert(&map, "b", 2), CDS_STATUS_INSERTED);
    EXPECT_TRUE(str_int_map_remove(&map, "a"));
    EXPECT_FALSE(str_int_map_remove(&map, "a"));
    EXPECT_FALSE(str_int_map_contains(&map, "a"));
    EXPECT_TRUE(str_int_map_contains(&map, "b"));
    EXPECT_EQ(str_int_map_size(&map), 1u);
    str_int_map_drop(&map);
}

TEST_F(HashMap, LookupsContinueBehindRemovedEntriesOfTheSameProbeSequence) {
    collide_map_t map = {}; /* every key hashes to the same slot: one long sequence */
    for (uint32_t i = 0; i < 6; i++) {
        ASSERT_EQ(collide_map_insert(&map, i, static_cast<int>(i)), CDS_STATUS_INSERTED);
    }
    ASSERT_TRUE(collide_map_remove(&map, 1));
    ASSERT_TRUE(collide_map_remove(&map, 3));
    for (uint32_t i : {0u, 2u, 4u, 5u}) {
        ASSERT_NE(collide_map_get(&map, i), nullptr) << i;
        EXPECT_EQ(*collide_map_get(&map, i), static_cast<int>(i));
    }
    EXPECT_FALSE(collide_map_contains(&map, 1));
    EXPECT_FALSE(collide_map_contains(&map, 3));
    EXPECT_FALSE(collide_map_contains(&map, 6));
    EXPECT_FALSE(collide_map_remove(&map, 6)); /* a key that isn't there, behind tombstones */
    collide_map_drop(&map);
}

TEST_F(HashMap, InsertReusesTheSlotOfARemovedEntry) {
    collide_map_t map = {};
    for (uint32_t i = 0; i < 5; i++) {
        ASSERT_EQ(collide_map_insert(&map, i, 0), CDS_STATUS_INSERTED);
    }
    size_t occupied = map.occupied;
    ASSERT_TRUE(collide_map_remove(&map, 2));
    ASSERT_EQ(collide_map_insert(&map, 9, 9), CDS_STATUS_INSERTED);
    EXPECT_EQ(map.occupied, occupied); /* it moved into the tombstone */
    EXPECT_EQ(collide_map_size(&map), 5u);
    EXPECT_EQ(*collide_map_get(&map, 9), 9);
    /* an existing key behind a tombstone is not inserted twice */
    ASSERT_TRUE(collide_map_remove(&map, 0));
    EXPECT_EQ(collide_map_insert(&map, 4, 1), CDS_STATUS_EXISTING);
    EXPECT_EQ(collide_map_size(&map), 4u);
    collide_map_drop(&map);
}

TEST_F(HashMap, RemovingEverythingLeavesAnUsableMap) {
    collide_map_t map = {};
    for (int round = 0; round < 3; round++) {
        for (uint32_t i = 0; i < 20; i++) {
            ASSERT_EQ(collide_map_insert(&map, i, round), CDS_STATUS_INSERTED);
        }
        for (uint32_t i = 0; i < 20; i++) {
            ASSERT_TRUE(collide_map_remove(&map, i));
        }
        EXPECT_EQ(collide_map_size(&map), 0u);
        EXPECT_FALSE(collide_map_contains(&map, 0));
    }
    collide_map_drop(&map);
}

TEST_F(HashMap, TombstonesDoNotMakeTheTableGrowWithoutLimit) {
    u32_map_t map = {};
    for (uint32_t i = 0; i < 200000; i++) {
        ASSERT_EQ(u32_map_insert(&map, i, i), CDS_STATUS_INSERTED);
        ASSERT_TRUE(u32_map_remove(&map, i));
    }
    EXPECT_LE(u32_map_capacity(&map), 16u);
    EXPECT_EQ(u32_map_size(&map), 0u);
    u32_map_drop(&map);
}

TEST_F(HashMap, RandomOperationsBehaveLikeAReferenceMap) {
    std::map<uint32_t, uint32_t> reference;
    u32_map_t map = {};
    uint32_t state = 12345;
    auto next = [&state] {
        state = state * 1664525u + 1013904223u;
        return state >> 8;
    };
    for (int step = 0; step < 100000; step++) {
        uint32_t key = next() % 500;
        switch (next() % 3) {
        case 0:
            {
                cds_status_t status = u32_map_insert(&map, key, static_cast<uint32_t>(step));
                EXPECT_EQ(status, reference.count(key) ? CDS_STATUS_EXISTING : CDS_STATUS_INSERTED);
                reference.emplace(key, static_cast<uint32_t>(step));
                break;
            }
        case 1:
            EXPECT_EQ(u32_map_remove(&map, key), reference.erase(key) == 1);
            break;
        default:
            {
                uint32_t * value = u32_map_get(&map, key);
                ASSERT_EQ(value != nullptr, reference.count(key) == 1);
                if (value) {
                    ASSERT_EQ(*value, reference[key]);
                }
            }
        }
        ASSERT_EQ(u32_map_size(&map), reference.size());
    }
    u32_map_drop(&map);
}

/* ---------------------------------------------------------------- clear, drop, reserve */

TEST_F(HashMap, ClearRemovesAllEntriesButKeepsTheStorage) {
    str_int_map_t map = {};
    for (int i = 0; i < 100; i++) {
        ASSERT_EQ(str_int_map_insert(&map, keyOf(i).c_str(), i), CDS_STATUS_INSERTED);
    }
    size_t capacity = str_int_map_capacity(&map);
    size_t live = cds_test_alloc_live();
    str_int_map_clear(&map);
    EXPECT_EQ(str_int_map_size(&map), 0u);
    EXPECT_EQ(str_int_map_capacity(&map), capacity);
    EXPECT_EQ(cds_test_alloc_live(), 1u); /* only the slots, all key copies are gone */
    EXPECT_GT(live, 1u);
    EXPECT_FALSE(str_int_map_contains(&map, keyOf(5).c_str()));
    ASSERT_EQ(str_int_map_insert(&map, keyOf(5).c_str(), 5), CDS_STATUS_INSERTED);
    EXPECT_EQ(map.occupied, 1u); /* tombstones are gone too */
    str_int_map_drop(&map);
}

TEST_F(HashMap, DropFreesEverythingAndLeavesAnUsableMap) {
    str_int_map_t map = {};
    for (int i = 0; i < 100; i++) {
        ASSERT_EQ(str_int_map_insert(&map, keyOf(i).c_str(), i), CDS_STATUS_INSERTED);
    }
    str_int_map_drop(&map);
    EXPECT_EQ(cds_test_alloc_live(), 0u);
    EXPECT_EQ(map.slots, nullptr);
    EXPECT_EQ(str_int_map_capacity(&map), 0u);
    ASSERT_EQ(str_int_map_insert(&map, "again", 1), CDS_STATUS_INSERTED);
    str_int_map_drop(&map);
    str_int_map_drop(&map); /* dropping twice is fine */
}

TEST_F(HashMap, ReserveMakesRoomSoThatInsertsDoNotAllocateOrMoveValues) {
    u32_map_t map = {};
    ASSERT_TRUE(u32_map_reserve(&map, 100));
    ASSERT_EQ(u32_map_insert(&map, 0, 0), CDS_STATUS_INSERTED);
    uint32_t * first = u32_map_get(&map, 0);
    size_t calls = cds_test_alloc_calls();
    for (uint32_t i = 1; i < 100; i++) {
        ASSERT_EQ(u32_map_insert(&map, i, i), CDS_STATUS_INSERTED);
    }
    EXPECT_EQ(cds_test_alloc_calls(), calls);
    EXPECT_EQ(u32_map_get(&map, 0), first);
    u32_map_drop(&map);
}

TEST_F(HashMap, ReserveOfNothingOrLessThanThereIsDoesNothing) {
    u32_map_t map = {};
    EXPECT_TRUE(u32_map_reserve(&map, 0));
    EXPECT_EQ(cds_test_alloc_calls(), 0u);
    ASSERT_TRUE(u32_map_reserve(&map, 1000));
    size_t capacity = u32_map_capacity(&map);
    EXPECT_TRUE(u32_map_reserve(&map, 10));
    EXPECT_EQ(u32_map_capacity(&map), capacity);
    u32_map_drop(&map);
}

TEST_F(HashMap, ReserveKeepsTheExistingEntries) {
    u32_map_t map = {};
    for (uint32_t i = 0; i < 10; i++) {
        ASSERT_EQ(u32_map_insert(&map, i, i + 100), CDS_STATUS_INSERTED);
    }
    ASSERT_TRUE(u32_map_reserve(&map, 5000));
    for (uint32_t i = 0; i < 10; i++) {
        ASSERT_EQ(*u32_map_get(&map, i), i + 100);
    }
    u32_map_drop(&map);
}

TEST_F(HashMap, ReserveFailsIfTheTableWouldNotFitIntoMemoryAddressableBySizeT) {
    u32_map_t map = {};
    ASSERT_EQ(u32_map_insert(&map, 1, 1), CDS_STATUS_INSERTED);
    EXPECT_FALSE(u32_map_reserve(&map, SIZE_MAX));
    EXPECT_FALSE(u32_map_reserve(&map, SIZE_MAX / 2));
    EXPECT_FALSE(u32_map_reserve(&map, SIZE_MAX / 8)); /* the slots would need more than SIZE_MAX bytes */
    EXPECT_EQ(*u32_map_get(&map, 1), 1u);
    u32_map_drop(&map);
}

/* ---------------------------------------------------------------- iteration */

TEST_F(HashMap, IterationVisitsEveryEntryExactlyOnce) {
    str_int_map_t map = {};
    std::map<std::string, int> expected;
    for (int i = 0; i < 300; i++) {
        ASSERT_EQ(str_int_map_insert(&map, keyOf(i).c_str(), i), CDS_STATUS_INSERTED);
        expected[keyOf(i)] = i;
    }
    for (int i = 0; i < 300; i += 3) { /* iteration has to skip the tombstones */
        ASSERT_TRUE(str_int_map_remove(&map, keyOf(i).c_str()));
        expected.erase(keyOf(i));
    }
    std::map<std::string, int> seen;
    size_t visits = 0;
    for (str_int_map_iter_t it = str_int_map_iter(&map); str_int_map_next(&it);) {
        seen[*it.key] = *it.val;
        visits++;
    }
    EXPECT_EQ(visits, expected.size());
    EXPECT_EQ(seen, expected);
    str_int_map_drop(&map);
}

TEST_F(HashMap, IterationAllowsToModifyTheValues) {
    u32_map_t map = {};
    for (uint32_t i = 0; i < 20; i++) {
        ASSERT_EQ(u32_map_insert(&map, i, i), CDS_STATUS_INSERTED);
    }
    for (u32_map_iter_t it = u32_map_iter(&map); u32_map_next(&it);) {
        *it.val += 1000;
    }
    for (uint32_t i = 0; i < 20; i++) {
        EXPECT_EQ(*u32_map_get(&map, i), i + 1000);
    }
    u32_map_drop(&map);
}

TEST_F(HashMap, IteratorStaysAtTheEnd) {
    u32_map_t map = {};
    ASSERT_EQ(u32_map_insert(&map, 1, 1), CDS_STATUS_INSERTED);
    u32_map_iter_t it = u32_map_iter(&map);
    EXPECT_TRUE(u32_map_next(&it));
    EXPECT_FALSE(u32_map_next(&it));
    EXPECT_FALSE(u32_map_next(&it));
    u32_map_drop(&map);
}

/* ---------------------------------------------------------------- update */

TEST_F(HashMap, UpdateWithTheDefaultAssignsTheValue) {
    str_int_map_t map = {};
    EXPECT_EQ(str_int_map_update(&map, "x", 1), CDS_STATUS_INSERTED);
    EXPECT_EQ(str_int_map_update(&map, "x", 2), CDS_STATUS_EXISTING);
    EXPECT_EQ(*str_int_map_get(&map, "x"), 2);
    EXPECT_EQ(str_int_map_size(&map), 1u);
    str_int_map_drop(&map);
}

TEST_F(HashMap, UpdateAppendsToTheArrayOfAKey) {
    reference_map_t map = {};
    EXPECT_EQ(reference_map_update(&map, "end", 0x202), CDS_STATUS_INSERTED);
    EXPECT_EQ(reference_map_update(&map, "end", 0x210), CDS_STATUS_EXISTING);
    EXPECT_EQ(reference_map_update(&map, "end", 0x21A), CDS_STATUS_EXISTING);
    EXPECT_EQ(reference_map_update(&map, "loop", 0x204), CDS_STATUS_INSERTED);
    int_array_t * end = reference_map_get(&map, "end");
    ASSERT_NE(end, nullptr);
    EXPECT_EQ(std::vector<int>(end->data, end->data + end->size), std::vector<int>({0x202, 0x210, 0x21A}));
    EXPECT_EQ(reference_map_get(&map, "loop")->size, 1u);
    EXPECT_EQ(reference_map_size(&map), 2u);
    size_t total = 0;
    for (reference_map_iter_t it = reference_map_iter(&map); reference_map_next(&it);) {
        total += it.val->size;
    }
    EXPECT_EQ(total, 4u);
    reference_map_drop(&map);
}

TEST_F(HashMap, ANewEntryOfUpdateStartsWithAnInitializedValue) {
    reference_map_t map = {};
    ASSERT_EQ(reference_map_update(&map, "a", 1), CDS_STATUS_INSERTED);
    EXPECT_EQ(reference_map_get(&map, "a")->size, 1u);
    reference_map_drop(&map);
    /* without a VAL_INIT hook the value is zeroed */
    u32_map_t zeroed = {};
    ASSERT_EQ(u32_map_update(&zeroed, 3, 0), CDS_STATUS_INSERTED);
    EXPECT_EQ(*u32_map_get(&zeroed, 3), 0u);
    u32_map_drop(&zeroed);
}

TEST_F(HashMap, AFailingUpdateRollsBackANewEntry) {
    checked_map_t map = {};
    EXPECT_EQ(checked_map_update(&map, "bad", -1), CDS_STATUS_ERROR);
    EXPECT_FALSE(checked_map_contains(&map, "bad"));
    EXPECT_EQ(checked_map_size(&map), 0u);
    EXPECT_EQ(checked_map_update(&map, "good", 5), CDS_STATUS_INSERTED);
    EXPECT_EQ(checked_map_size(&map), 1u);
    checked_map_drop(&map);
}

TEST_F(HashMap, AFailingUpdateLeavesAnExistingEntryAsItIs) {
    checked_map_t map = {};
    ASSERT_EQ(checked_map_update(&map, "k", 5), CDS_STATUS_INSERTED);
    EXPECT_EQ(checked_map_update(&map, "k", -1), CDS_STATUS_ERROR);
    ASSERT_TRUE(checked_map_contains(&map, "k"));
    EXPECT_EQ(*checked_map_get(&map, "k"), 5);
    EXPECT_EQ(checked_map_size(&map), 1u);
    checked_map_drop(&map);
}

TEST_F(HashMap, MapsCanContainMaps) {
    nested_map_t map = {};
    for (uint32_t i = 0; i < 100; i++) {
        ASSERT_EQ(nested_map_update(&map, i % 2 ? "odd" : "even", pair_t{i, i * 2}) != CDS_STATUS_ERROR, true);
    }
    EXPECT_EQ(nested_map_size(&map), 2u);
    EXPECT_EQ(u32_map_size(nested_map_get(&map, "odd")), 50u);
    EXPECT_EQ(*u32_map_get(nested_map_get(&map, "even"), 98), 196u);
    EXPECT_TRUE(nested_map_remove(&map, "odd"));
    nested_map_drop(&map);
}

/* ---------------------------------------------------------------- ownership */

static char * text(char const * content) {
    char * copy = static_cast<char *>(cds_test_malloc(std::strlen(content) + 1));
    std::strcpy(copy, content);
    return copy;
}

TEST_F(HashMap, TheMapOwnsTheValuesThatAreMovedIn) {
    owned_map_t map = {};
    for (int i = 0; i < 50; i++) {
        ASSERT_EQ(owned_map_insert(&map, keyOf(i).c_str(), text("value")), CDS_STATUS_INSERTED);
    }
    ASSERT_TRUE(owned_map_remove(&map, keyOf(0).c_str())); /* the hook releases the removed value */
    owned_map_clear(&map);
    ASSERT_EQ(owned_map_insert(&map, "a", text("kept until drop")), CDS_STATUS_INSERTED);
    owned_map_drop(&map);
}

TEST_F(HashMap, TheCallerKeepsTheValueIfInsertDoesNotTakeIt) {
    owned_map_t map = {};
    char * first = text("first");
    ASSERT_EQ(owned_map_insert(&map, "k", first), CDS_STATUS_INSERTED);
    char * second = text("second");
    ASSERT_EQ(owned_map_insert(&map, "k", second), CDS_STATUS_EXISTING);
    EXPECT_STREQ(*owned_map_get(&map, "k"), "first");
    cds_test_free(second); /* still ours */
    owned_map_drop(&map);
}

TEST_F(HashMap, UpdateCanReplaceAnOwnedValueAndReleaseTheOldOne) {
    owned_map_t map = {};
    ASSERT_EQ(owned_map_update(&map, "k", text("old")), CDS_STATUS_INSERTED);
    ASSERT_EQ(owned_map_update(&map, "k", text("new")), CDS_STATUS_EXISTING);
    EXPECT_STREQ(*owned_map_get(&map, "k"), "new");
    owned_map_drop(&map);
}

/* ---------------------------------------------------------------- allocation failures */

TEST_F(HashMap, InsertFailsCleanlyWhenTheAllocationFails) {
    str_int_map_t map = {};
    cds_test_alloc_fail_after(0);
    EXPECT_EQ(str_int_map_insert(&map, "a", 1), CDS_STATUS_ERROR);
    cds_test_alloc_reset();
    EXPECT_EQ(str_int_map_size(&map), 0u);
    EXPECT_EQ(map.slots, nullptr);
    EXPECT_EQ(str_int_map_insert(&map, "a", 1), CDS_STATUS_INSERTED); /* and the map still works */
    str_int_map_drop(&map);
}

TEST_F(HashMap, FailingToCloneTheKeyLeavesTheMapUnchanged) {
    str_int_map_t map = {};
    ASSERT_EQ(str_int_map_insert(&map, "a", 1), CDS_STATUS_INSERTED);
    cds_test_alloc_fail_after(0); /* there is room, only the copy of the key fails */
    EXPECT_EQ(str_int_map_insert(&map, "b", 2), CDS_STATUS_ERROR);
    EXPECT_EQ(str_int_map_update(&map, "c", 3), CDS_STATUS_ERROR);
    cds_test_alloc_reset();
    EXPECT_EQ(str_int_map_size(&map), 1u);
    EXPECT_EQ(map.occupied, 1u);
    EXPECT_FALSE(str_int_map_contains(&map, "b"));
    str_int_map_drop(&map);
}

TEST_F(HashMap, FailingToGrowLeavesTheMapUnchanged) {
    u32_map_t map = {};
    uint32_t inserted = 0;
    while (inserted < 6) { /* 6 of 8 slots: the next insert has to grow */
        ASSERT_EQ(u32_map_insert(&map, inserted, inserted), CDS_STATUS_INSERTED);
        inserted++;
    }
    cds_test_alloc_fail_after(0);
    EXPECT_EQ(u32_map_insert(&map, 100, 1), CDS_STATUS_ERROR);
    cds_test_alloc_reset();
    EXPECT_EQ(u32_map_size(&map), 6u);
    for (uint32_t i = 0; i < 6; i++) {
        ASSERT_EQ(*u32_map_get(&map, i), i);
    }
    EXPECT_FALSE(u32_map_contains(&map, 100));
    u32_map_drop(&map);
}

TEST_F(HashMap, ReserveFailsCleanlyWhenTheAllocationFails) {
    u32_map_t map = {};
    ASSERT_EQ(u32_map_insert(&map, 1, 1), CDS_STATUS_INSERTED);
    cds_test_alloc_fail_after(0);
    EXPECT_FALSE(u32_map_reserve(&map, 1000));
    cds_test_alloc_reset();
    EXPECT_EQ(*u32_map_get(&map, 1), 1u);
    u32_map_drop(&map);
}

TEST_F(HashMap, EveryInsertionSurvivesAFailureOfEveryAllocation) {
    ForEveryAllocationFailure([] {
        str_int_map_t map = {};
        size_t inserted = 0;
        for (int i = 0; i < 40; i++) {
            if (str_int_map_insert(&map, keyOf(i).c_str(), i) != CDS_STATUS_INSERTED) {
                EXPECT_EQ(str_int_map_size(&map), inserted) << "a failed insert changed the map";
                for (size_t j = 0; j < inserted; j++) {
                    EXPECT_NE(str_int_map_get(&map, keyOf(static_cast<int>(j)).c_str()), nullptr);
                }
                break;
            }
            inserted++;
        }
        str_int_map_drop(&map);
    });
}

TEST_F(HashMap, EveryUpdateOfAMapOfArraysSurvivesAFailureOfEveryAllocation) {
    ForEveryAllocationFailure([] {
        reference_map_t map = {};
        for (int i = 0; i < 30; i++) {
            if (reference_map_update(&map, keyOf(i % 5).c_str(), i) == CDS_STATUS_ERROR) {
                break;
            }
        }
        for (reference_map_iter_t it = reference_map_iter(&map); reference_map_next(&it);) {
            EXPECT_GT(it.val->size, 0u) << "an entry without a value was left behind";
        }
        reference_map_drop(&map);
    });
}

TEST_F(HashMap, EveryNestedUpdateSurvivesAFailureOfEveryAllocation) {
    ForEveryAllocationFailure([] {
        nested_map_t map = {};
        for (uint32_t i = 0; i < 40; i++) {
            if (nested_map_update(&map, keyOf(static_cast<int>(i % 3)).c_str(), pair_t{i, i}) == CDS_STATUS_ERROR) {
                break;
            }
        }
        nested_map_drop(&map);
    });
}

TEST_F(HashMap, RemoveAndClearNeverAllocate) {
    str_int_map_t map = {};
    for (int i = 0; i < 20; i++) {
        ASSERT_EQ(str_int_map_insert(&map, keyOf(i).c_str(), i), CDS_STATUS_INSERTED);
    }
    cds_test_alloc_fail_after(0);
    EXPECT_TRUE(str_int_map_remove(&map, keyOf(3).c_str()));
    EXPECT_FALSE(str_int_map_remove(&map, "missing"));
    EXPECT_TRUE(str_int_map_contains(&map, keyOf(4).c_str()));
    str_int_map_clear(&map);
    EXPECT_EQ(cds_test_alloc_calls(), 0u);
    cds_test_alloc_reset();
    str_int_map_drop(&map);
}
