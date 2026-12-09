#pragma once
#include <cstdint>
#include <list>

namespace quant::book {

using Price    = std::int64_t;   // ticks (cents)
using Quantity = std::int64_t;
using OrderId  = std::uint64_t;

enum class Side : std::uint8_t { Buy, Sell };

struct Order {
    Price price;
    Quantity quantity;
    OrderId id;
    Side side;

    bool operator==(const Order&) const = default;
};

static_assert(sizeof(Order) == 32);

struct Trade {
    OrderId aggressor_id;
    OrderId resting_id;
    Price price;
    Quantity quantity;
    Side aggressor_side;

    bool operator==(const Trade&) const = default;
};

using Level = std::list<Order>;

} // namespace quant::book
