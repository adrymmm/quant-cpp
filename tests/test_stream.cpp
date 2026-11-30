#include "id_pool.hpp"
#include "stream.hpp"
#include <gtest/gtest.h>

using quant::bench::StreamParams;
using quant::bench::generate_stream;

TEST(StreamTest, SameSeedSameStream) {
    const StreamParams params{.count = 100'000};
    const auto msgs1 = generate_stream(params);
    const auto msgs2 = generate_stream(params);
    EXPECT_EQ(msgs1.size(), params.count);
    EXPECT_EQ(msgs1, msgs2);
}

TEST(StreamTest, DifferentSeedDifferentStream) {
    const StreamParams params1{.count = 100'000, .seed=42};
    const StreamParams params2{.count = 100'000, .seed=43};
    const auto msgs1 = generate_stream(params1);
    const auto msgs2 = generate_stream(params2);
    EXPECT_EQ(msgs1.size(), params1.count);
    EXPECT_NE(msgs1, msgs2);
}

