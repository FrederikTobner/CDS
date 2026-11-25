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
#include <string>
#include <vector>

#include "fixture.h"

namespace {

bool IsPowerOfTwo(size_t value) {
    return value != 0 && (value & (value - 1)) == 0;
}

} // namespace

TEST_F(CdsTest, MapZeroInitialisedIsEmpty) {
    counter_t map = {};
    EXPECT_EQ(map.size, 0u);
    EXPECT_EQ(map.capacity, 0u);
    EXPECT_EQ(counter_find(&map, 1), nullptr);
    EXPECT_FALSE(counter_remove(&map, 1));
    EXPECT_EQ(counter_sum_values(&map), 0u);
    counter_clear(&map);
    EXPECT_TRUE(counter_reserve(&map, 0));
    counter_drop(&map);
    cds_drop(&map);
    EXPECT_EQ(cds_test_alloc_calls(), 0u);
}

TEST_F(CdsTest, MapInsertFindAndExisting) {
    counter_t map = {};
    EXPECT_EQ(counter_insert(&map, 7, 70), CDS_STATUS_INSERTED);
    EXPECT_EQ(counter_insert(&map, 8, 80), CDS_STATUS_INSERTED);
    EXPECT_EQ(counter_insert(&map, 7, 99), CDS_STATUS_EXISTING);
    EXPECT_EQ(map.size, 2u);
    ASSERT_NE(counter_find(&map, 7), nullptr);
    EXPECT_EQ(*counter_find(&map, 7), 70u) << "an existing entry is not overwritten";
    EXPECT_EQ(*counter_find(&map, 8), 80u);
    EXPECT_EQ(counter_find(&map, 9), nullptr);
    counter_drop(&map);
}

TEST_F(CdsTest, MapGetOrInsertStartsWithAZeroValue) {
    counter_t map = {};
    for (int round = 0; round < 3; round++) {
        uint32_t * count = counter_get_or_insert(&map, 5);
        ASSERT_NE(count, nullptr);
        EXPECT_EQ(*count, static_cast<uint32_t>(round));
        (*count)++;
    }
    EXPECT_EQ(map.size, 1u);
    counter_drop(&map);
}

TEST_F(CdsTest, MapKeepsAllEntriesWhileItGrows) {
    counter_t map = {};
    const uint32_t count = 20000;
    for (uint32_t key = 0; key < count; key++) {
        ASSERT_EQ(counter_insert(&map, key, key * 2), CDS_STATUS_INSERTED);
        ASSERT_TRUE(IsPowerOfTwo(map.capacity));
        ASSERT_LE(map.used, map.capacity - map.capacity / 4) << "the load factor of 3/4 is never exceeded";
    }
    ASSERT_EQ(map.size, count);
    for (uint32_t key = 0; key < count; key++) {
        uint32_t * value = counter_find(&map, key);
        ASSERT_NE(value, nullptr) << key;
        ASSERT_EQ(*value, key * 2);
    }
    EXPECT_EQ(counter_find(&map, count), nullptr);
    counter_drop(&map);
}

TEST_F(CdsTest, MapRemoveAndReinsert) {
    counter_t map = {};
    for (uint32_t key = 0; key < 1000; key++) {
        ASSERT_EQ(counter_insert(&map, key, key), CDS_STATUS_INSERTED);
    }
    for (uint32_t key = 0; key < 1000; key += 2) {
        ASSERT_TRUE(counter_remove(&map, key));
    }
    EXPECT_FALSE(counter_remove(&map, 0)) << "already removed";
    EXPECT_FALSE(counter_remove(&map, 5000)) << "never inserted";
    ASSERT_EQ(map.size, 500u);
    for (uint32_t key = 0; key < 1000; key++) {
        EXPECT_EQ(counter_find(&map, key) != nullptr, key % 2 == 1) << key;
    }
    for (uint32_t key = 0; key < 1000; key += 2) {
        ASSERT_EQ(counter_insert(&map, key, key + 1), CDS_STATUS_INSERTED);
    }
    ASSERT_EQ(map.size, 1000u);
    EXPECT_EQ(*counter_find(&map, 4), 5u);
    EXPECT_EQ(*counter_find(&map, 5), 5u);
    counter_drop(&map);
}

TEST_F(CdsTest, MapTombstonesAreCleanedUpInsteadOfGrowingTheMapForever) {
    // Insert and remove again and again: the live entries never exceed 20, so the capacity has to stay small
    counter_t map = {};
    for (uint32_t round = 0; round < 50000; round++) {
        ASSERT_EQ(counter_insert(&map, round, round), CDS_STATUS_INSERTED);
        if (round >= 20) {
            ASSERT_TRUE(counter_remove(&map, round - 20));
        }
    }
    EXPECT_EQ(map.size, 20u);
    EXPECT_LE(map.capacity, 64u);
    for (uint32_t key = 49980; key < 50000; key++) {
        ASSERT_NE(counter_find(&map, key), nullptr) << key;
    }
    counter_drop(&map);
}

TEST_F(CdsTest, MapWorksIfEveryKeyHasTheSameHash) {
    collide_t map = {};
    for (uint32_t key = 0; key < 500; key++) {
        ASSERT_EQ(collide_insert(&map, key, key), CDS_STATUS_INSERTED);
    }
    for (uint32_t key = 0; key < 500; key += 3) {
        ASSERT_TRUE(collide_remove(&map, key));
    }
    for (uint32_t key = 0; key < 500; key++) {
        uint32_t * value = collide_find(&map, key);
        ASSERT_EQ(value != nullptr, key % 3 != 0) << key;
        if (value) {
            ASSERT_EQ(*value, key);
        }
    }
    collide_drop(&map);
}

TEST_F(CdsTest, MapClearKeepsTheStorageAndTheMapCanBeUsedAgain) {
    counter_t map = {};
    for (uint32_t key = 0; key < 100; key++) {
        ASSERT_EQ(counter_insert(&map, key, key), CDS_STATUS_INSERTED);
    }
    size_t capacity = map.capacity;
    counter_clear(&map);
    EXPECT_EQ(map.size, 0u);
    EXPECT_EQ(map.used, 0u);
    EXPECT_EQ(map.capacity, capacity);
    EXPECT_EQ(counter_find(&map, 5), nullptr);
    EXPECT_EQ(counter_sum_values(&map), 0u);
    ASSERT_EQ(counter_insert(&map, 5, 50), CDS_STATUS_INSERTED);
    EXPECT_EQ(*counter_find(&map, 5), 50u);
    counter_drop(&map);
}

TEST_F(CdsTest, MapReserveAvoidsRehashing) {
    counter_t map = {};
    ASSERT_TRUE(counter_reserve(&map, 1000));
    size_t capacity = map.capacity;
    EXPECT_TRUE(IsPowerOfTwo(capacity));
    EXPECT_GE(capacity - capacity / 4, 1000u);
    for (uint32_t key = 0; key < 1000; key++) {
        ASSERT_EQ(counter_insert(&map, key, key), CDS_STATUS_INSERTED);
    }
    EXPECT_EQ(map.capacity, capacity) << "no rehash was needed";
    EXPECT_TRUE(counter_reserve(&map, 10)) << "reserving less is fine";
    EXPECT_EQ(map.capacity, capacity);
    counter_drop(&map);
}

TEST_F(CdsTest, MapReserveFailureKeepsTheMap) {
    counter_t map = {};
    ASSERT_EQ(counter_insert(&map, 1, 10), CDS_STATUS_INSERTED);
    cds_test_alloc_fail_after(0);
    EXPECT_FALSE(counter_reserve(&map, 100000));
    cds_test_alloc_reset();
    EXPECT_EQ(map.size, 1u);
    EXPECT_EQ(*counter_find(&map, 1), 10u);
    counter_drop(&map);
}

TEST_F(CdsTest, MapReserveFailsWithoutAllocatingIfTheSizeOverflows) {
    counter_t map = {};
    EXPECT_FALSE(counter_reserve(&map, SIZE_MAX));
    EXPECT_FALSE(counter_reserve(&map, SIZE_MAX / 2));
    EXPECT_EQ(cds_test_alloc_calls(), 0u);
    EXPECT_EQ(map.capacity, 0u);
}

TEST_F(CdsTest, MapCopiesTheKeysItIsGiven) {
    names_t map = {};
    char buffer[16];
    std::memcpy(buffer, "first", sizeof "first");
    ASSERT_EQ(names_insert(&map, buffer, 1), CDS_STATUS_INSERTED);
    std::memcpy(buffer, "second", sizeof "second");
    ASSERT_EQ(names_insert(&map, buffer, 2), CDS_STATUS_INSERTED);
    std::memset(buffer, 'x', sizeof buffer - 1); // the map must not depend on the buffer any more
    buffer[sizeof buffer - 1] = '\0';
    std::string first = "first";
    ASSERT_NE(names_find(&map, first.c_str()), nullptr) << "keys are compared by content";
    EXPECT_EQ(*names_find(&map, first.c_str()), 1);
    EXPECT_EQ(*names_find(&map, "second"), 2);
    EXPECT_EQ(names_find(&map, "third"), nullptr);
    EXPECT_EQ(names_insert(&map, "first", 3), CDS_STATUS_EXISTING);
    ASSERT_TRUE(names_remove(&map, "first"));
    EXPECT_EQ(names_find(&map, "first"), nullptr);
    names_drop(&map); // releases the copies of the keys
}

TEST_F(CdsTest, MapThatTakesKeysOverOwnsThem) {
    owned_t map = {};
    char * label = cds_test_strdup("loop");
    ASSERT_NE(label, nullptr);
    ASSERT_EQ(owned_insert(&map, label, 1), CDS_STATUS_INSERTED); // the map owns the label now
    EXPECT_NE(owned_find(&map, "loop"), nullptr);
    for (int i = 1; i < 6; i++) { // fill the table up to its load limit, the next insert has to rehash
        std::string name = "label" + std::to_string(i);
        char * text = cds_test_strdup(name.c_str());
        ASSERT_NE(text, nullptr);
        ASSERT_EQ(owned_insert(&map, text, i), CDS_STATUS_INSERTED);
    }

    char * duplicate = cds_test_strdup("loop");
    ASSERT_NE(duplicate, nullptr);
    ASSERT_EQ(owned_insert(&map, duplicate, 2), CDS_STATUS_EXISTING);
    cds_test_free(duplicate); // not consumed: the caller keeps it

    char * other = cds_test_strdup("end");
    ASSERT_NE(other, nullptr);
    cds_test_alloc_fail_after(0);
    ASSERT_EQ(owned_insert(&map, other, 3), CDS_STATUS_ERROR); // out of memory (the rehash): not consumed either
    cds_test_alloc_reset();
    cds_test_free(other);

    EXPECT_EQ(map.size, 6u);
    EXPECT_EQ(*owned_find(&map, "loop"), 1);
    owned_drop(&map); // frees the label that was handed over
}

TEST_F(CdsTest, MapInsertOutOfMemoryLeavesTheMapAndTheCallerAlone) {
    names_t map = {};
    cds_test_alloc_fail_after(0);
    EXPECT_EQ(names_insert(&map, "key", 1), CDS_STATUS_ERROR);
    EXPECT_EQ(names_get_or_insert(&map, "key"), nullptr);
    cds_test_alloc_reset();
    EXPECT_EQ(map.size, 0u);
    EXPECT_EQ(names_find(&map, "key"), nullptr);
    EXPECT_EQ(names_insert(&map, "key", 1), CDS_STATUS_INSERTED);
    names_drop(&map);
}

TEST_F(CdsTest, MapKeyCloneFailureLeavesTheMapUsable) {
    flaky_t map = {};
    for (uint32_t key = 0; key < 20; key++) {
        ASSERT_EQ(flaky_insert(&map, key, static_cast<int>(key)), CDS_STATUS_INSERTED);
    }
    ASSERT_TRUE(flaky_remove(&map, 3)); // leaves a tombstone behind
    cds_test_clone_fail = 1;
    EXPECT_EQ(flaky_get_or_insert(&map, 100), nullptr);
    EXPECT_EQ(flaky_insert(&map, 101, 1), CDS_STATUS_ERROR);
    EXPECT_EQ(flaky_insert(&map, 3, 1), CDS_STATUS_ERROR) << "also if the slot was a tombstone";
    cds_test_clone_fail = 0;
    EXPECT_EQ(map.size, 19u);
    EXPECT_EQ(flaky_find(&map, 100), nullptr);
    for (uint32_t key = 0; key < 20; key++) {
        EXPECT_EQ(flaky_find(&map, key) != nullptr, key != 3) << key;
    }
    EXPECT_EQ(flaky_insert(&map, 100, 5), CDS_STATUS_INSERTED);
    EXPECT_EQ(flaky_insert(&map, 3, 6), CDS_STATUS_INSERTED);
    EXPECT_EQ(map.size, 21u);
    flaky_drop(&map);
}

TEST_F(CdsTest, MapKeysCanUseAnotherEquality) {
    nocase_t map = {};
    ASSERT_EQ(nocase_insert(&map, "Alice", 1), CDS_STATUS_INSERTED);
    EXPECT_EQ(nocase_insert(&map, "ALICE", 2), CDS_STATUS_EXISTING);
    EXPECT_EQ(nocase_insert(&map, "bob", 3), CDS_STATUS_INSERTED);
    EXPECT_EQ(map.size, 2u);
    ASSERT_NE(nocase_find(&map, "aLiCe"), nullptr);
    EXPECT_EQ(*nocase_find(&map, "aLiCe"), 1);
    EXPECT_EQ(nocase_find(&map, "alic"), nullptr);
    nocase_drop(&map);
}

TEST_F(CdsTest, MapKeysCanBeBytewiseComparedStructs) {
    point_set_t set = {};
    EXPECT_EQ(point_set_insert(&set, point{1, 2}, cds_unit{}), CDS_STATUS_INSERTED);
    EXPECT_EQ(point_set_insert(&set, point{1, 2}, cds_unit{}), CDS_STATUS_EXISTING);
    EXPECT_EQ(point_set_insert(&set, point{2, 1}, cds_unit{}), CDS_STATUS_INSERTED);
    EXPECT_EQ(set.size, 2u);
    EXPECT_NE(point_set_find(&set, point{2, 1}), nullptr);
    EXPECT_EQ(point_set_find(&set, point{9, 9}), nullptr);
    for (int x = 0; x < 100; x++) {
        for (int y = 0; y < 50; y++) {
            point_set_insert(&set, point{static_cast<uint8_t>(x), static_cast<uint8_t>(y)}, cds_unit{});
        }
    }
    EXPECT_EQ(set.size, 5000u) << "(1,2) and (2,1) are inside the range that is inserted afterwards";
    point_set_drop(&set);
}

TEST_F(CdsTest, MapWithLargeKeysAndValues) {
    wide_map_t map = {};
    for (uint64_t i = 0; i < 2000; i++) {
        wide_key key = {static_cast<uint32_t>(i), static_cast<uint32_t>(i * 7), i * 1000003u};
        big value = {};
        value.id = i;
        value.weight = static_cast<double>(i);
        std::snprintf(value.name, sizeof value.name, "v%llu", static_cast<unsigned long long>(i));
        ASSERT_EQ(wide_map_insert(&map, key, value), CDS_STATUS_INSERTED);
    }
    for (uint64_t i = 0; i < 2000; i++) {
        wide_key key = {static_cast<uint32_t>(i), static_cast<uint32_t>(i * 7), i * 1000003u};
        big * value = wide_map_find(&map, key);
        ASSERT_NE(value, nullptr);
        ASSERT_EQ(value->id, i);
        ASSERT_EQ(std::string(value->name), "v" + std::to_string(i));
    }
    wide_key missing = {1, 2, 3};
    EXPECT_EQ(wide_map_find(&map, missing), nullptr);
    wide_map_drop(&map);
}

TEST_F(CdsTest, MapValuesCanBeContainers) {
    refs_t map = {};
    const char * labels[] = {"loop", "end", "start"};
    for (int i = 0; i < 30; i++) {
        int_array_t * list = refs_get_or_insert(&map, labels[i % 3]);
        ASSERT_NE(list, nullptr);
        ASSERT_TRUE(int_array_add(list, i)); // add straight into the value of the map
    }
    ASSERT_EQ(map.size, 3u);
    EXPECT_EQ(refs_find(&map, "loop")->size, 10u);
    EXPECT_EQ(refs_find(&map, "end")->data[1], 4);
    EXPECT_EQ(refs_total_entries(&map), 435u);
    size_t live = cds_test_alloc_live();
    ASSERT_TRUE(refs_remove(&map, "end")); // the nested array is released together with the entry
    EXPECT_LT(cds_test_alloc_live(), live);
    refs_drop(&map);
}

TEST_F(CdsTest, MapsCanBeNestedInMaps) {
    outer_t map = {};
    for (uint32_t group = 0; group < 20; group++) {
        counter_t * inner = outer_get_or_insert(&map, group); // never initialised by hand
        ASSERT_NE(inner, nullptr);
        for (uint32_t key = 0; key < 100; key++) {
            uint32_t * count = counter_get_or_insert(inner, key);
            ASSERT_NE(count, nullptr);
            *count += group;
        }
    }
    ASSERT_EQ(map.size, 20u);
    EXPECT_EQ(outer_find(&map, 7)->size, 100u);
    EXPECT_EQ(*counter_find(outer_find(&map, 7), 42), 7u);
    EXPECT_EQ(outer_total_values(&map), 100u * 190u);
    outer_remove(&map, 3);
    cds_drop(&map); // generic: every inner map is dropped too
    EXPECT_EQ(cds_test_alloc_live(), 0u);
}

TEST_F(CdsTest, MapsOfSetsInsideArrays) {
    graph_array_t graphs = {};
    for (uint32_t g = 0; g < 4; g++) {
        graph_t graph = {};
        for (uint32_t node = 0; node < 5; node++) {
            point_set_t * set = graph_get_or_insert(&graph, node);
            ASSERT_NE(set, nullptr);
            for (uint8_t i = 0; i <= node; i++) {
                ASSERT_NE(point_set_insert(set, point{i, static_cast<uint8_t>(g)}, cds_unit{}), CDS_STATUS_ERROR);
            }
        }
        ASSERT_TRUE(graph_array_add(&graphs, graph));
    }
    EXPECT_EQ(graph_array_total_points(&graphs), 4u * (1 + 2 + 3 + 4 + 5));
    graph_array_remove(&graphs, 1);
    EXPECT_EQ(graph_array_total_points(&graphs), 3u * 15);
    graph_array_drop(&graphs);
}

TEST_F(CdsTest, MapDropHooksRunExactlyOncePerEntry) {
    tracked_map_t map = {};
    for (uint32_t key = 1; key <= 100; key++) {
        ASSERT_EQ(tracked_map_insert(&map, key, tracked{static_cast<int>(key)}), CDS_STATUS_INSERTED);
    }
    EXPECT_EQ(cds_test_key_clone_count, 100u);
    for (uint32_t key = 1; key <= 10; key++) {
        ASSERT_TRUE(tracked_map_remove(&map, key));
    }
    EXPECT_EQ(cds_test_key_drop_count, 10u);
    EXPECT_EQ(cds_test_drop_count, 10u);
    EXPECT_EQ(cds_test_drop_id_sum, 55);
    EXPECT_EQ(tracked_map_insert(&map, 50, tracked{999}), CDS_STATUS_EXISTING);
    EXPECT_EQ(cds_test_drop_count, 10u) << "an existing entry is not touched";
    tracked_map_clear(&map);
    EXPECT_EQ(cds_test_key_drop_count, 100u);
    EXPECT_EQ(cds_test_drop_count, 100u);
    EXPECT_EQ(cds_test_drop_id_sum, 5050);
    tracked_map_drop(&map); // nothing is left, nothing is dropped twice
    EXPECT_EQ(cds_test_key_drop_count, 100u);
    EXPECT_EQ(cds_test_drop_count, 100u);
}

TEST_F(CdsTest, MapOperationsSurviveEveryAllocationFailure) {
    ForEveryAllocationFailure([] {
        refs_t map = {};
        char key[16];
        for (int i = 0; i < 12; i++) {
            std::snprintf(key, sizeof key, "label%d", i % 5);
            size_t before = map.size;
            int_array_t * list = refs_get_or_insert(&map, key);
            if (!list) {
                EXPECT_EQ(map.size, before) << "a failed insert changed the map";
                continue;
            }
            (void)int_array_add(list, i);
        }
        (void)refs_reserve(&map, 100);
        (void)refs_remove(&map, "label1");
        refs_clear(&map);
        refs_drop(&map);

        names_t names = {};
        for (int i = 0; i < 40; i++) {
            std::snprintf(key, sizeof key, "name%d", i);
            size_t before = names.size;
            cds_status_t status = names_insert(&names, key, i);
            EXPECT_EQ(names.size, before + (status == CDS_STATUS_INSERTED ? 1u : 0u));
        }
        names_drop(&names);
    });
}

TEST_F(CdsTest, ForeachVisitsEveryEntryExactlyOnce) {
    counter_t map = {};
    EXPECT_EQ(counter_visit_each_key_once(&map, 4096), 0u);
    for (uint32_t key = 0; key < 1000; key++) {
        ASSERT_EQ(counter_insert(&map, key, 1), CDS_STATUS_INSERTED);
    }
    EXPECT_EQ(counter_visit_each_key_once(&map, 4096), 1000u);
    for (uint32_t key = 0; key < 1000; key += 4) {
        ASSERT_TRUE(counter_remove(&map, key)); // tombstones are skipped
    }
    EXPECT_EQ(counter_visit_each_key_once(&map, 4096), 750u);
    EXPECT_EQ(counter_sum_values(&map), 750u);
    EXPECT_EQ(counter_count_until_value(&map, 1), 1u) << "break leaves the loop at the first entry";
    EXPECT_EQ(counter_count_until_value(&map, 7), 750u) << "without a match every entry is visited";
    counter_drop(&map);
}
