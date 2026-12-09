#pragma once
#include "book_types.hpp"
#include "levels.hpp"
#include <functional>
#include <cassert>
#include <stdexcept>
#include <algorithm>
#include <optional>
#include <unordered_map>
#include <vector>

namespace quant::book {

template<template <typename> class Levels>
class BasicOrderBook {
public:
    // highest resting buy price; std::nullopt if no bids
    [[nodiscard]] std::optional<Price> best_bid() const {
        if (bids_.empty()) return std::nullopt;
        return bids_.best_price();
    }

    // highest resting sell price; std::nullopt if no asks
    [[nodiscard]] std::optional<Price> best_ask() const {
        if (asks_.empty()) return std::nullopt;
        return asks_.best_price();
    }

    // matching at resting prices against opposite side; remainder rests, fills in order
    // throw std::invalid_argument if quantity <= 0 or id already in book
    [[nodiscard]] std::vector<Trade> add_limit(const Order& order) {
        if (order.quantity <= 0) throw std::invalid_argument("quantity must be positive");
        if (index_.contains(order.id)) throw std::invalid_argument("duplicate order id");
        std::vector<Trade> trades;
        Quantity remainder = order.quantity;
        if (order.side == Side::Buy) {
            trades = match_against(asks_, order.id, order.side, remainder, order.price);
            rest(bids_, order, remainder);
        } 
        else {
            trades = match_against(bids_, order.id, order.side, remainder, order.price);
            rest(asks_, order, remainder);
        }
        return trades;
    }

    // matching at resting prices against opposite side; remainder dropped, fills in order
    // throws std::invalid_argument if quantity <= 0
    [[nodiscard]] std::vector<Trade> add_market(OrderId id, Side side, Quantity quantity) {
        if (quantity <= 0) throw std::invalid_argument("quantity must be positive");
        if (index_.contains(id)) throw std::invalid_argument("duplicate order id");
        if (side == Side::Buy) {
            return match_against(asks_, id, side, quantity, std::nullopt);
        } 
        else {
            return match_against(bids_, id, side, quantity, std::nullopt);
        }
    }

    // remove resting order; return false if id is not in book
    bool cancel(OrderId id) {
        auto it = index_.find(id);
        // if id not found .find returns .end()
        if (it == index_.end()) return false;
        const auto& loc = it->second;

        if (loc.side == Side::Buy) {
            erase_order(bids_, loc);
        }
        else {
            erase_order(asks_, loc);
        }
        index_.erase(it);
        return true;
    }

    // returns true if id is in orderbook
    bool contains(OrderId id) const {
        return index_.contains(id);
    }

private:
    struct OrderLocation{  Price price; Level::iterator it; Side side; };
    template <typename BookSide>
    void rest(BookSide& own, const Order& order, Quantity remainder) {
        if (remainder <= 0) return;
        auto& level = own.get_or_create(order.price); //get price level or create new one
        Order resting = order;
        resting.quantity = remainder;
        // appending to end of price level list and get iterator for idx
        auto it = level.insert(level.end(), resting);
        index_.emplace(order.id, OrderLocation{order.price, it, order.side});
    }

    template <typename BookSide>
    void erase_order(BookSide& side, const OrderLocation& loc) {
        Level* level = side.find_or_none(loc.price);
        assert(level);
        //erase order from level
        level->erase(loc.it);
        // if price level empty remove from map
        if (level->empty()) side.erase(loc.price);
    }

    // fills against opposite best-first; decrements remainder by filled quantity. 
    template <typename BookSide>
    std::vector<Trade> match_against(BookSide& opposite, OrderId id, Side side, Quantity& remainder, std::optional<Price> limit ) {    
        std::vector<Trade> trades;
        while (remainder > 0) {
            if (opposite.empty()) return trades;
            
            Price price = opposite.best_price();
            Level& level = opposite.best_level();

            // market (no limit), crosses, doesn't cross
            bool crosses = !limit || (side == Side::Buy && price <= *limit) || (side == Side::Sell && price >= *limit);

            if (!crosses) return trades;
            
            auto& resting =  level.front();
            const Quantity fill = std::min(remainder, resting.quantity);

            Trade trade { .aggressor_id = id, .resting_id = resting.id,
                .price = resting.price, .quantity = fill, .aggressor_side = side
            };
            trades.push_back(trade);
            remainder -= fill;
            resting.quantity -= fill;
            
            // pop from list and erase from idx if resting was drained
            if (resting.quantity == 0) {
                index_.erase(resting.id);
                // pop from Levl
                level.pop_front();
                // erase whole price level if empty
                if (level.empty()) opposite.pop_best();
            }
        }
        return trades;
    }

    Levels<std::greater<>> bids_;
    Levels<std::less<>> asks_;
    std::unordered_map<OrderId, OrderLocation> index_;
};

using OrderBook = BasicOrderBook<MapLevels>;

} // namespace quant::book
