#pragma once
#include <vector>
#include <cstdint>
#include <variant>
#include <cstddef>
#include <cassert>
#include "quant/book/order_book.hpp"


namespace quant::bench {

namespace detail {
template <class... Ts> struct overloaded : Ts... { using Ts::operator()...; };
}

inline constexpr book::OrderId kTakerId = 0;

struct Limit {
    quant::book::Side side;
    quant::book::OrderId id;
    quant::book::Price price;
    quant::book::Quantity quantity;
    bool operator==(const Limit&) const = default;
};

struct Market {
    quant::book::Side side;
    quant::book::Quantity quantity;
    bool operator==(const Market&) const = default;
};

struct Cancel {
    quant::book::OrderId id;
    bool operator==(const Cancel&) const = default;
};

using Message = std::variant<Limit, Market, Cancel>;

struct StreamParams {
    std::size_t count = 1'000'000;
    int limit_pct = 50;
    int cancel_pct = 45;
    int market_pct = 5;
    double mean_geom_offset = 2.00;
    quant::book::Price fixed_mid = 10'000;
    quant::book::Quantity max_qty = 100;
    std::uint64_t seed = 42;
};

// Returns count messages for replay into a fresh book.
// Same params (incl. seed) -> same stream.
// Mix ~ limit/cancel/market pcts.
// Cancels hit live ids; none live -> limit instead.
// Throws std::invalid_argument on bad params.
[[nodiscard]] std::vector<Message> generate_stream(const StreamParams& params);

// applies order book operation to message taken from stream
// needs to be iterated over all messages; return vector of trades for
// appropriate operation (Limit, Market, Cancel)
template <typename Book>
std::vector<quant::book::Trade> apply(Book& book, const Message& msg) {
    return std::visit(quant::bench::detail::overloaded{
    [&book](const Limit& m)  {
            return book.add_limit({.price=m.price, .quantity=m.quantity, .id=m.id, .side=m.side});
        },
    [&book](const Cancel& m) -> std::vector<quant::book::Trade> {
            [[maybe_unused]] const bool hit = book.cancel(m.id);
            assert(hit);
            return {};
        },
    [&book](const Market& m) {
            return book.add_market(kTakerId, m.side, m.quantity);
        }, 
    }, msg);
}

} // namespace quant::bench
