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

#include <bitset>
#include <cstdint>
#include <cstring>
#include <string>
#include <unordered_set>

#include <gtest/gtest.h>

#include "cds/cds.h"

TEST(HooksTest, Fnv1aMatchesTheReferenceValues) {
    EXPECT_EQ(cds_fnv1a("", 0), 0x811c9dc5u);
    EXPECT_EQ(cds_fnv1a("a", 1), 0xe40c292cu);
    EXPECT_EQ(cds_fnv1a("foobar", 6), 0xbf9cf968u);
    EXPECT_EQ(cds_fnv1a("test", 4), 0xafd071e5u);
}

TEST(HooksTest, Fnv1aOnlyLooksAtTheGivenNumberOfBytes) {
    EXPECT_EQ(cds_fnv1a("testing", 4), cds_fnv1a("test", 4));
    EXPECT_NE(cds_fnv1a("testing", 5), cds_fnv1a("test", 4));
}

TEST(HooksTest, HashMixIsAPermutationThatSpreadsTheBits) {
    // Neighbouring inputs (the typical keys: 0, 1, 2, ...) must not end up neighbouring each other, and no two inputs
    // may share an output, otherwise entries would collide for no reason
    std::unordered_set<size_t> seen;
    for (size_t i = 0; i < 1000000; i++) {
        ASSERT_TRUE(seen.insert(cds_hash_mix(i)).second) << i;
    }
    int differingBits = 0;
    for (size_t i = 0; i < 64; i++) {
        differingBits += static_cast<int>(std::bitset<64>(cds_hash_mix(i) ^ cds_hash_mix(i + 1)).count());
    }
    EXPECT_GT(differingBits / 64, 20) << "on average a third of the bits change if the input changes by one";
}

TEST(HooksTest, ValueHooksCompareNumbersAndPointers) {
    uint32_t a = 5, b = 5, c = 6;
    EXPECT_EQ(CDS_HASH_VALUE(&a), CDS_HASH_VALUE(&b));
    EXPECT_TRUE(CDS_EQ_VALUE(&a, &b));
    EXPECT_FALSE(CDS_EQ_VALUE(&a, &c));
    int x = 0, y = 0;
    int * px = &x;
    int * py = &y;
    int * px2 = &x;
    EXPECT_TRUE(CDS_EQ_VALUE(&px, &px2));
    EXPECT_FALSE(CDS_EQ_VALUE(&px, &py));
    EXPECT_NE(CDS_HASH_VALUE(&px), CDS_HASH_VALUE(&py));
}

TEST(HooksTest, ByteHooksCompareTheWholeKey) {
    struct Key {
        uint8_t x, y;
    };
    Key a{1, 2}, b{1, 2}, c{1, 3};
    EXPECT_EQ(CDS_HASH_BYTES(&a), CDS_HASH_BYTES(&b));
    EXPECT_NE(CDS_HASH_BYTES(&a), CDS_HASH_BYTES(&c));
    EXPECT_TRUE(CDS_EQ_BYTES(&a, &b));
    EXPECT_FALSE(CDS_EQ_BYTES(&a, &c));
}

TEST(HooksTest, StringHooksCompareByContent) {
    char first[] = "label";
    char second[] = "label";
    char const * a = first;
    char const * b = second;
    char const * c = "other";
    EXPECT_NE(a, b);
    EXPECT_EQ(cds_cstr_hash(&a), cds_cstr_hash(&b));
    EXPECT_EQ(cds_cstr_hash(&a), cds_fnv1a("label", 5));
    EXPECT_TRUE(cds_cstr_eq(&a, &b));
    EXPECT_FALSE(cds_cstr_eq(&a, &c));
}

TEST(HooksTest, StringCloneCopiesAndDropReleasesAndClearsThePointer) {
    char const * source = "hello";
    char const * copy = nullptr;
    ASSERT_TRUE(cds_cstr_clone(&source, &copy));
    ASSERT_NE(copy, nullptr);
    EXPECT_NE(copy, source);
    EXPECT_STREQ(copy, "hello");
    cds_cstr_drop(&copy);
    EXPECT_EQ(copy, nullptr);
}

TEST(VersionTest, MacrosMatchTheVersionOfTheProject) {
    EXPECT_STREQ(CDS_VERSION_STRING, CDS_TEST_PROJECT_VERSION);
    std::string const expected = std::to_string(CDS_VERSION_MAJOR) + "." + std::to_string(CDS_VERSION_MINOR) + "." +
                                 std::to_string(CDS_VERSION_PATCH);
    EXPECT_EQ(expected, CDS_VERSION_STRING);
    EXPECT_EQ(CDS_VERSION, CDS_VERSION_MAJOR * 10000 + CDS_VERSION_MINOR * 100 + CDS_VERSION_PATCH);
}
