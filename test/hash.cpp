#include <cstdint>
#include <cstring>
#include <set>

#include "fixture.h"

extern "C" {
#include <cds/hash.h>
}

class Hash : public CdsTest {};

TEST_F(Hash, BytesAndStringsOfTheSameContentHashTheSame) {
    EXPECT_EQ(cds_hash_cstr("label"), cds_hash_bytes("label", 5));
    EXPECT_EQ(cds_hash_cstr(""), cds_hash_bytes("", 0));
}

TEST_F(Hash, StringHashMatchesTheFnv1aTestVectors) {
    if (sizeof(size_t) < 8) {
        GTEST_SKIP() << "the reference values are 64 bit";
    }
    EXPECT_EQ(cds_hash_cstr(""), static_cast<size_t>(0xcbf29ce484222325ull));
    EXPECT_EQ(cds_hash_cstr("a"), static_cast<size_t>(0xaf63dc4c8601ec8cull));
    EXPECT_EQ(cds_hash_cstr("foobar"), static_cast<size_t>(0x85944171f73967e8ull));
}

TEST_F(Hash, DifferentInputsGiveDifferentHashes) {
    EXPECT_NE(cds_hash_cstr("loop"), cds_hash_cstr("pool"));
    EXPECT_NE(cds_hash_cstr("a"), cds_hash_cstr("b"));
}

TEST_F(Hash, MixSpreadsSequentialValuesOverTheLowBits) {
    /* The map uses the low bits as the index: sequential keys must not end up in sequential (or equal) slots */
    std::set<size_t> slots;
    for (uint32_t i = 0; i < 64; i++) {
        slots.insert(cds_hash_u32(i) & 63);
    }
    EXPECT_GT(slots.size(), 30u); /* a perfect spread would be 64, the identity would be 64 but in order */
    EXPECT_NE(cds_hash_u32(1) & 63, (cds_hash_u32(0) + 1) & 63);
    EXPECT_NE(cds_hash_u64(1), cds_hash_u64(2));
    EXPECT_NE(cds_hash_mix(0), cds_hash_mix(1));
}

TEST_F(Hash, CstrEqualComparesTheContent) {
    char a[] = "same";
    char b[] = "same";
    EXPECT_TRUE(cds_cstr_equal(a, b));
    EXPECT_FALSE(cds_cstr_equal("same", "sam"));
    EXPECT_FALSE(cds_cstr_equal("", "x"));
}
