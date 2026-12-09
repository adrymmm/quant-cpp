#include "id_pool.hpp"
#include "quant/book/levels.hpp"
#include "quant/book/order_book.hpp"
#include "stream.hpp"
#include <gtest/gtest.h>
#include <variant>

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

// 50/45/5 limit/cancel/pct
TEST(StreamTest, MessageTypeRightProportions) {
    const StreamParams params{.count = 100'000, .seed=42};
    const auto msgs = generate_stream(params);
    std::size_t limit_total = 0;
    std::size_t cancel_total = 0;
    std::size_t market_total = 0;

    for (const auto& msg: msgs) {
        if (std::holds_alternative<quant::bench::Limit>(msg)) limit_total++;
        else if (std::holds_alternative<quant::bench::Cancel>(msg)) cancel_total++;
        else if (std::holds_alternative<quant::bench::Market>(msg)) market_total++;
    }
    EXPECT_EQ(msgs.size(), params.count);
    EXPECT_EQ(limit_total + cancel_total + market_total, 100'000);
    
    double limit_pct = static_cast<double>(limit_total) / params.count;
    double cancel_pct =static_cast<double>(cancel_total) / params.count;
    double market_pct =static_cast<double>(market_total) / params.count;
    
    EXPECT_NEAR(limit_pct, params.limit_pct / 100.0, 0.01);
    EXPECT_NEAR(cancel_pct, params.cancel_pct / 100.0, 0.01);
    EXPECT_NEAR(market_pct, params.market_pct / 100.0, 0.01);
}

TEST(StreamTest, ReplayIntoFreshBook) {
    const StreamParams params{.count = 100'000, .seed=42};
    const auto msgs = generate_stream(params);
    quant::book::OrderBook book;
    std::size_t total_trades = 0;

    for (const auto& msg : msgs) {
        total_trades += apply(book, msg).size();
    }

    EXPECT_GT(total_trades, 0u);
}

TEST(StreamTest, MapAndVectorBooksProduceIdenticalTrades) {
    const StreamParams params{.count = 100'000,.seed=42};
    const auto msgs = generate_stream(params);
    quant::book::BasicOrderBook<quant::book::MapLevels> map_book;
    std::vector<quant::book::Trade> map_trades;

    for (const auto& msg : msgs) {
        auto t = apply(map_book, msg);
        map_trades.insert(map_trades.end(), t.begin(), t.end());
    }
    quant::book::BasicOrderBook<quant::book::VectorLevels> v_book;
    std::vector<quant::book::Trade> v_trades;

    for (const auto& msg : msgs) {
        auto t = apply(v_book, msg);
        v_trades.insert(v_trades.end(), t.begin(), t.end());
    }

    ASSERT_FALSE(map_trades.empty());
    EXPECT_EQ(map_trades.size(), v_trades.size());
    EXPECT_EQ(map_trades, v_trades);
}
