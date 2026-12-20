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

// Random operations on the containers and on a standard library container, which has to end up with the same content
#include <algorithm>
#include <cstdint>
#include <map>
#include <random>
#include <vector>

#include "fixture.h"

TEST_F(CdsTest, MapBehavesLikeAStdMapUnderRandomOperations) {
    std::mt19937 random(12345);
    std::map<uint32_t, uint32_t> model;
    counter map = {};
    const uint32_t keySpace = 3000;
    for (int step = 0; step < 300000; step++) {
        uint32_t key = static_cast<uint32_t>(random() % keySpace);
        switch (random() % 5) {
        case 0:
        case 1:
            { // get_or_insert and add to the value
                uint32_t * value = counter_get_or_insert(&map, key);
                ASSERT_NE(value, nullptr);
                ASSERT_EQ(*value, model[key]) << "key " << key << " in step " << step;
                *value += 1;
                model[key] += 1;
                break;
            }
        case 2:
            { // insert, which never overwrites
                uint32_t newValue = static_cast<uint32_t>(random());
                cds_status_t status = counter_insert(&map, key, newValue);
                if (model.count(key)) {
                    ASSERT_EQ(status, CDS_STATUS_EXISTING);
                } else {
                    ASSERT_EQ(status, CDS_STATUS_INSERTED);
                    model[key] = newValue;
                }
                break;
            }
        case 3:
            { // remove
                ASSERT_EQ(counter_remove(&map, key), model.erase(key) == 1) << "key " << key << " in step " << step;
                break;
            }
        default:
            { // find
                uint32_t * value = counter_find(&map, key);
                auto expected = model.find(key);
                ASSERT_EQ(value != nullptr, expected != model.end());
                if (value) {
                    ASSERT_EQ(*value, expected->second);
                }
            }
        }
        ASSERT_EQ(map.size, model.size());
        if (step % 50000 == 0) {
            counter_clear(&map);
            model.clear();
        }
    }
    // The content as seen by CDS_FOREACH is exactly the content of the model
    std::vector<uint32_t> keys(model.size() + 1), values(model.size() + 1);
    ASSERT_EQ(counter_collect(&map, keys.data(), values.data(), keys.size()), model.size());
    std::map<uint32_t, uint32_t> seen;
    for (size_t i = 0; i < model.size(); i++) {
        seen[keys[i]] = values[i];
    }
    EXPECT_EQ(seen, model);
    counter_drop(&map);
}

TEST_F(CdsTest, ArrayBehavesLikeAStdVectorUnderRandomOperations) {
    std::mt19937 random(54321);
    std::vector<int> model;
    int_array array = {};
    for (int step = 0; step < 100000; step++) {
        switch (random() % 6) {
        case 0:
        case 1:
            ASSERT_TRUE(int_array_add(&array, step));
            model.push_back(step);
            break;
        case 2:
            {
                size_t index = model.empty() ? 0 : random() % (model.size() + 1);
                ASSERT_TRUE(int_array_insert(&array, index, -step));
                model.insert(model.begin() + static_cast<std::ptrdiff_t>(index), -step);
                break;
            }
        case 3:
            if (!model.empty()) {
                size_t index = random() % model.size();
                int_array_remove(&array, index);
                model.erase(model.begin() + static_cast<std::ptrdiff_t>(index));
            }
            break;
        case 4:
            if (!model.empty()) {
                size_t index = random() % model.size();
                int_array_swap_remove(&array, index);
                model[index] = model.back();
                model.pop_back();
            }
            break;
        default:
            if (!model.empty()) {
                int popped = 0;
                int_array_pop(&array, &popped);
                ASSERT_EQ(popped, model.back());
                model.pop_back();
            }
            if (step % 1000 == 0) {
                ASSERT_TRUE(int_array_shrink_to_fit(&array));
            }
        }
        ASSERT_EQ(array.size, model.size());
    }
    ASSERT_EQ(array.size, model.size());
    EXPECT_TRUE(std::equal(model.begin(), model.end(), array.data));
    int_array_drop(&array);
}
