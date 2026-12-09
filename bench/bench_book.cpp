#include "stream.hpp"
#include "quant/book/order_book.hpp"
#include <chrono>
#include <vector>
#include <algorithm>
#include <cstddef>
#include <iostream>
#include <stdexcept>
#include <string>

namespace qbe = quant::bench;

namespace qb = quant::book;

namespace {

struct BenchResult {
    std::size_t trades;
    double batch_mean_ns;
    std::chrono::nanoseconds p50;
    std::chrono::nanoseconds p99;
};

// Three replays (warm-up, batch, per-op), each into a fresh Book built before the clock.
// Throws if the three trade totals differ.
template <typename Book>
BenchResult run_bench(const std::vector<qbe::Message>& msgs) {
    using clock = std::chrono::steady_clock;

    std::size_t warm_trades = 0;
    {
        Book warm_book;
        for (const auto& msg : msgs) warm_trades += qbe::apply(warm_book, msg).size();
    }

    std::size_t batch_trades = 0;
    Book batch_book;
    const auto t0 = clock::now();
    for (const auto& msg : msgs) batch_trades += qbe::apply(batch_book, msg).size();
    const auto t1 = clock::now();

    std::vector<std::chrono::nanoseconds> samples;
    samples.reserve(msgs.size());
    std::size_t per_op_trades = 0;
    Book per_op_book;
    for (const auto& msg : msgs) {
        const auto s0 = clock::now();
        per_op_trades += qbe::apply(per_op_book, msg).size();
        const auto s1 = clock::now();
        samples.push_back(std::chrono::duration_cast<std::chrono::nanoseconds>(s1 - s0));
    }

    if (warm_trades != batch_trades || batch_trades != per_op_trades) {
        throw std::runtime_error("trade totals differ: warm=" + std::to_string(warm_trades) +
                                 " batch=" + std::to_string(batch_trades) +
                                 " per-op=" + std::to_string(per_op_trades));
    }

    const std::chrono::duration<double, std::nano> total = t1 - t0;
    std::sort(samples.begin(), samples.end());
    return {batch_trades,
            total.count() / static_cast<double>(msgs.size()),
            samples[samples.size() / 2],
            samples[samples.size() * 99 / 100]};
}

double clock_overhead_ns(std::size_t n) {
    const auto t0 = std::chrono::steady_clock::now();
    auto last = t0;
    for (std::size_t k = 0; k < n; ++k) last = std::chrono::steady_clock::now();
    const std::chrono::duration<double, std::nano> total = last - t0;
    return total.count() / static_cast<double>(n);
}

void print(const char* name, const BenchResult& r) {
    std::cout << name << '\n'
              << "  trades:     " << r.trades << '\n'
              << "  batch mean: " << r.batch_mean_ns << " ns/op\n"
              << "  per-op p50: " << r.p50.count() << " ns\n"
              << "  per-op p99: " << r.p99.count() << " ns\n";
}

} // namespace

int main() {
    const qbe::StreamParams params;
    const auto msgs = qbe::generate_stream(params);

    try {
        const auto map_res = run_bench<qb::BasicOrderBook<qb::MapLevels>>(msgs);
        const auto vec_res = run_bench<qb::BasicOrderBook<qb::VectorLevels>>(msgs);

        if (map_res.trades != vec_res.trades) {
            throw std::runtime_error("map and vector trade totals differ");
        }

        std::cout << "messages:       " << msgs.size() << '\n';
        print("map", map_res);
        print("vector", vec_res);
        std::cout << "clock overhead: " << clock_overhead_ns(msgs.size()) << " ns/call\n";
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
