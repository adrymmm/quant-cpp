#include "quant/book/order_book.hpp"
#include <gtest/gtest.h>
#include <optional>
#include <stdexcept>

namespace qb = quant::book;

template <typename Book>
class BookTest : public ::testing::Test {};

using BookTypes = ::testing::Types<qb::BasicOrderBook<qb::MapLevels>,
                                   qb::BasicOrderBook<qb::VectorLevels>>;

TYPED_TEST_SUITE(BookTest, BookTypes);

TYPED_TEST(BookTest, EmptyBookHasNoBestPrices) {
    TypeParam book;
    EXPECT_EQ(book.best_ask(), std::nullopt);
    EXPECT_EQ(book.best_bid(), std::nullopt);
}

TYPED_TEST(BookTest, RestingBidSetsBestBid) {
    TypeParam book;
    const qb::Order buy_order{.price = 100, .quantity = 20, .id=1, .side=qb::Side::Buy};
    std::vector<qb::Trade> trades = book.add_limit(buy_order);
    EXPECT_TRUE(trades.empty());
    EXPECT_EQ(book.best_bid(), 100);
    EXPECT_EQ(book.best_ask(), std::nullopt);
}

TYPED_TEST(BookTest, CrossingLimitTradesAtRestingPrice) {
    TypeParam book;
    const qb::Order buy_order{.price = 100, .quantity = 20, .id=1, .side=qb::Side::Buy};
    const qb::Order sell_order{.price = 95, .quantity = 20, .id=2, .side=qb::Side::Sell};
    std::vector<qb::Trade> trades1 = book.add_limit(sell_order);
    std::vector<qb::Trade> trades2 = book.add_limit(buy_order);

    ASSERT_EQ(trades2.size(), 1u);
    EXPECT_EQ(trades2[0], (qb::Trade{ .aggressor_id = 1, .resting_id = 2,
                                      .price = 95,       .quantity = 20,
                                      .aggressor_side = qb::Side::Buy,}));
    EXPECT_TRUE(trades1.empty());
    EXPECT_EQ(book.best_ask(), std::nullopt);
    EXPECT_EQ(book.best_bid(), std::nullopt);
}

TYPED_TEST(BookTest, MultiLevelSweep) {
    TypeParam book;
    const qb::Order buy_order{.price = 100, .quantity = 40, .id=1, .side=qb::Side::Buy};
    const qb::Order sell_order1{.price = 95, .quantity = 30, .id=2, .side=qb::Side::Sell};
    const qb::Order sell_order2{.price = 94, .quantity = 20, .id=3, .side=qb::Side::Sell};

    std::vector<qb::Trade> trades1 = book.add_limit(sell_order1);
    std::vector<qb::Trade> trades2 = book.add_limit(sell_order2);

    std::vector<qb::Trade> trades3 = book.add_limit(buy_order);

    ASSERT_EQ(trades3.size(), 2u);

    // First trade should be 94 
    EXPECT_EQ(trades3[0], (qb::Trade{ .aggressor_id = 1, .resting_id = 3,
                                      .price = 94,       .quantity = 20,
                                      .aggressor_side = qb::Side::Buy,}));

    EXPECT_EQ(trades3[1], (qb::Trade{ .aggressor_id = 1, .resting_id = 2,
                                      .price = 95,       .quantity = 20,
                                      .aggressor_side = qb::Side::Buy,}));

    EXPECT_TRUE(trades1.empty());
    EXPECT_TRUE(trades2.empty());

    EXPECT_EQ(book.best_ask(), 95);
    EXPECT_EQ(book.best_bid(), std::nullopt);
}

TYPED_TEST(BookTest, PartialFillRestAtFront) {
    TypeParam book;
    const qb::Order buy_order{.price = 100, .quantity = 4, .id=1, .side=qb::Side::Buy};
    const qb::Order sell_order1{.price = 100, .quantity = 10, .id=2, .side=qb::Side::Sell};
    const qb::Order sell_order2{.price = 100, .quantity = 5, .id=3, .side=qb::Side::Sell};

    const auto trades1 = book.add_limit(sell_order1);
    const auto trades2 = book.add_limit(sell_order2);
    const auto trades3 = book.add_limit(buy_order);
    
    ASSERT_EQ(trades3.size(), 1u);
    EXPECT_TRUE(trades1.empty());
    EXPECT_TRUE(trades2.empty());

    EXPECT_EQ(trades3[0], (qb::Trade{ .aggressor_id = 1, .resting_id = 2,
                                      .price = 100,       .quantity = 4,
                                      .aggressor_side = qb::Side::Buy,}));
    
    const qb::Order buy_order1{.price = 100, .quantity = 8, .id=4, .side=qb::Side::Buy};
    std::vector<qb::Trade> trades4 = book.add_limit(buy_order1);

    // we should hit first sell up to 6 and second sell up to 2
    ASSERT_EQ(trades4.size(), 2u);

    EXPECT_EQ(trades4[0], (qb::Trade{ .aggressor_id = 4, .resting_id = 2,
                                      .price = 100,       .quantity = 6,
                                      .aggressor_side = qb::Side::Buy,}));

    EXPECT_EQ(trades4[1], (qb::Trade{ .aggressor_id = 4, .resting_id = 3,
                                      .price = 100,       .quantity = 2,
                                      .aggressor_side = qb::Side::Buy,}));
}

TYPED_TEST(BookTest, InvalidLimitThrows) {
    TypeParam book;
    const qb::Order zero{.price = 100, .quantity = 0, .id=1, .side=qb::Side::Buy};
    const qb::Order neg{.price = 100, .quantity = -2, .id=2, .side=qb::Side::Buy};
    const qb::Order valid{.price = 100, .quantity = 10, .id=3, .side=qb::Side::Buy};
    const qb::Order dup_id{.price = 100, .quantity = 20, .id=3, .side=qb::Side::Sell};

    EXPECT_THROW((void)book.add_limit(zero), std::invalid_argument);
    EXPECT_THROW((void)book.add_limit(neg), std::invalid_argument);

    EXPECT_FALSE(book.best_bid());
    
    const auto valid_trade = book.add_limit(valid);
    EXPECT_TRUE(valid_trade.empty());
    EXPECT_THROW((void)book.add_limit(dup_id), std::invalid_argument);
    const qb::Order probe{.price = 100, .quantity = 20, .id=4, .side=qb::Side::Sell};
    const auto probe_trade = book.add_limit(probe);
    ASSERT_EQ(probe_trade.size(), 1u);

    EXPECT_EQ(probe_trade[0], (qb::Trade{ .aggressor_id = 4, .resting_id = 3,
                                      .price = 100,       .quantity = 10,
                                      .aggressor_side = qb::Side::Sell,}));
}

TYPED_TEST(BookTest, CancelUnknownID) {
    TypeParam book;
    // empty cancel is false
    EXPECT_FALSE(book.cancel(42));
    const qb::Order sell{.price = 100, .quantity = 10, .id=1, .side=qb::Side::Sell};
    const auto trade = book.add_limit(sell);
    EXPECT_TRUE(trade.empty());

    EXPECT_TRUE(book.cancel(1));
    EXPECT_FALSE(book.cancel(1));
    EXPECT_EQ(book.best_ask(), std::nullopt);
}

TYPED_TEST(BookTest, CancelMidLevel) {
    TypeParam book;

    const qb::Order sell1{.price = 100, .quantity = 5, .id=1, .side=qb::Side::Sell};
    const qb::Order sell2{.price = 100, .quantity = 5, .id=2, .side=qb::Side::Sell};
    const qb::Order sell3{.price = 100, .quantity = 5, .id=3, .side=qb::Side::Sell};

    const auto t1 = book.add_limit(sell1);
    const auto t2 = book.add_limit(sell2);
    const auto t3 = book.add_limit(sell3);

    EXPECT_TRUE(t1.empty());
    EXPECT_TRUE(t2.empty());
    EXPECT_TRUE(t3.empty());

    EXPECT_TRUE(book.cancel(2));
    const qb::Order buy{.price = 100, .quantity = 10, .id=4, .side=qb::Side::Buy};
    const auto trades = book.add_limit(buy);
    ASSERT_EQ(trades.size(), 2u);

    EXPECT_EQ(trades[0], (qb::Trade{ .aggressor_id = 4, .resting_id = 1,
                                      .price = 100,       .quantity = 5,
                                      .aggressor_side = qb::Side::Buy,}));

    EXPECT_EQ(trades[1], (qb::Trade{ .aggressor_id = 4, .resting_id = 3,
                                      .price = 100,       .quantity = 5,
                                      .aggressor_side = qb::Side::Buy,}));
}

TYPED_TEST(BookTest, IndexConsistentAfterFill) {
    TypeParam book;

    const qb::Order sell1{.price = 100, .quantity = 10, .id=1, .side=qb::Side::Sell};
    const qb::Order buy1{.price = 100, .quantity = 10, .id=2, .side=qb::Side::Buy};

    const auto t1 = book.add_limit(sell1);
    const auto t2 = book.add_limit(buy1);
    ASSERT_TRUE(t1.empty());
    EXPECT_EQ(t2.size(), 1u);
    EXPECT_EQ(t2[0], (qb::Trade{ .aggressor_id = 2, .resting_id = 1,
                                      .price = 100,       .quantity = 10,
                                      .aggressor_side = qb::Side::Buy,}));
    
    // order 1 exhausted by order 2, cancel should return false
    EXPECT_FALSE(book.cancel(1));

    const qb::Order sell2{.price = 100, .quantity = 10, .id=3, .side=qb::Side::Sell};
    const qb::Order buy2{.price = 100, .quantity = 6, .id=4, .side=qb::Side::Buy};

    const auto t3 = book.add_limit(sell2);
    const auto t4 = book.add_limit(buy2);
    ASSERT_TRUE(t3.empty());
    EXPECT_EQ(t4.size(), 1u);
    EXPECT_EQ(t4[0], (qb::Trade{ .aggressor_id = 4, .resting_id = 3,
                                      .price = 100,       .quantity = 6,
                                      .aggressor_side = qb::Side::Buy,}));
    
    // partial fill means cancel works and returns true
    EXPECT_TRUE(book.cancel(3));
    // check if remaining order was removed
    EXPECT_FALSE(book.best_ask());
}

TYPED_TEST(BookTest, MarketDrainsBook) {
    TypeParam book;

    const qb::Order sell1{.price = 100, .quantity = 5, .id=1, .side=qb::Side::Sell};
    const qb::Order sell2{.price = 101, .quantity = 5, .id=2, .side=qb::Side::Sell};
    const auto t1 = book.add_limit(sell1);
    const auto t2 = book.add_limit(sell2);
    ASSERT_TRUE(t1.empty());
    ASSERT_TRUE(t2.empty());
    
    const auto t3 = book.add_market(3, qb::Side::Buy, 15);
    ASSERT_EQ(t3.size(), 2u);

    EXPECT_EQ(t3[0], (qb::Trade{ .aggressor_id = 3, .resting_id = 1,
                                      .price = 100,       .quantity = 5,
                                      .aggressor_side = qb::Side::Buy,}));
    EXPECT_EQ(t3[1], (qb::Trade{ .aggressor_id = 3, .resting_id = 2,
                                      .price = 101,       .quantity = 5,
                                      .aggressor_side = qb::Side::Buy,}));
    EXPECT_FALSE(book.best_ask());
    EXPECT_FALSE(book.best_bid());
}

TYPED_TEST(BookTest, InvalidMarketThrows) {
    TypeParam book;
    EXPECT_THROW((void)book.add_market(1, qb::Side::Buy, 0), std::invalid_argument);
    EXPECT_THROW((void)book.add_market(2, qb::Side::Buy, -3), std::invalid_argument);

    const qb::Order sell1{.price = 100, .quantity = 10, .id=5, .side=qb::Side::Sell};
    const auto t1 = book.add_limit(sell1);
    EXPECT_TRUE(t1.empty());
    // duplicate id
    EXPECT_THROW((void)book.add_market(5, qb::Side::Buy, 3), std::invalid_argument);
    const auto t2 = book.add_market(6, qb::Side::Buy, 10);
    ASSERT_EQ(t2.size(), 1u);
    EXPECT_EQ(t2[0], (qb::Trade{ .aggressor_id = 6, .resting_id = 5,
                                      .price = 100,       .quantity = 10,
                                      .aggressor_side = qb::Side::Buy,}));
}
