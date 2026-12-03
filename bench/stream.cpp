#include "stream.hpp"
#include "id_pool.hpp"
#include "quant/book/order_book.hpp"
#include <cstddef>
#include <random>
#include <cassert>
#include <variant>
#include <stdexcept>
#include <cmath>
#include <array>

namespace {

enum class Kind { Limit, Cancel, Market};
constexpr std::array<Kind, 3> kind_lookup{Kind::Limit, Kind::Cancel, Kind::Market};
template <class... Ts> struct overloaded : Ts... { using Ts::operator()...; };

} // namespace

namespace quant::bench {

std::vector<Message> generate_stream(const StreamParams& params) {
    if (params.limit_pct < 0)
        throw std::invalid_argument("limit_pct must be >= 0");
    if (params.cancel_pct < 0)
        throw std::invalid_argument("cancel_pct must be >= 0");
    if (params.market_pct < 0)
        throw std::invalid_argument("market_pct must be >= 0");
    if (params.limit_pct + params.cancel_pct + params.market_pct != 100)
        throw std::invalid_argument("limit_pct + cancel_pct + market_pct must equal 100");
    if (!std::isfinite(params.mean_geom_offset) || params.mean_geom_offset <= 0)
        throw std::invalid_argument("mean_geom_offset must be finite and > 0");
    if (params.max_qty < 1)
        throw std::invalid_argument("max_qty must be >= 1");
    if (params.fixed_mid < 1 )
        throw std::invalid_argument("fixed_mid must be > 0");

    std::mt19937_64 rng(params.seed);
    std::vector<Message> out;
    out.reserve(params.count);
    quant::book::OrderBook book;
    quant::bench::IdPool pool;
    quant::book::OrderId next_id = 1;

    std::discrete_distribution<> discrete_dis({static_cast<double>(params.limit_pct), static_cast<double>(params.cancel_pct), static_cast<double>(params.market_pct)});
    std::uniform_int_distribution<book::Quantity> qty_dis(1, params.max_qty);
    std::bernoulli_distribution bernoulli_dis(0.5);
    std::geometric_distribution<book::Price> geom_dis(1.0 / (1.0 + params.mean_geom_offset));
    for (std::size_t i = 0; i < params.count; i++) {
        auto r = discrete_dis(rng);

        // Index into kind array with discrete prob variable based on pcts
        const Kind drawn = kind_lookup[r];

        // if drawn a cancel but id pool is empty default to limit
        const Kind kind = (drawn == Kind::Cancel && pool.empty()) ? Kind::Limit : drawn;

        switch (kind) {
            case Kind::Limit:
                {
                const auto id = next_id++;
                const auto qty = qty_dis(rng);
                const auto side_bool = bernoulli_dis(rng);
                const auto side = (side_bool) ? book::Side::Buy : book::Side::Sell;
                const auto price = (side_bool) ? params.fixed_mid - 1 - geom_dis(rng) : params.fixed_mid + 1 + geom_dis(rng);
                [[maybe_unused]] const auto trades = book.add_limit({.price=price, .quantity=qty,.id=id, .side=side});
                pool.add(id);

                Message msg{Limit{.side=side, .id=id, .price=price, .quantity=qty}};
                out.push_back(msg);
                break;
                }
            case Kind::Cancel:
                {
                const auto id = pool.pick(rng);
                [[maybe_unused]] const bool status = book.cancel(*id);
                assert(status);
                pool.remove(*id);

                Message msg{Cancel{.id=*id}};
                out.push_back(msg);
                break;
                }
            case Kind::Market:
                {
                const auto qty = qty_dis(rng);
                const auto side_bool = bernoulli_dis(rng);
                const auto side = (side_bool) ? book::Side::Buy : book::Side::Sell;
                const auto trades = book.add_market(kTakerId, side, qty);
                
                for (const auto& t : trades)
                    // check if resting id sits in book, if it doesnt remove from pool
                    if (!book.contains(t.resting_id)) pool.remove(t.resting_id);

                Message msg{Market{.side=side, .quantity=qty}};
                out.push_back(msg);
                break;
                }
        }
    }
    return out;

}


std::vector<quant::book::Trade> apply(quant::book::OrderBook& book, const Message& msg) {
    return std::visit(overloaded{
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
