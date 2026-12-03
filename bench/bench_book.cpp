#include "stream.hpp"
#include "quant/book/order_book.hpp"
#include <chrono>
#include <vector>
#include <algorithm>
#include <cstddef>
#include <iostream>

namespace qbe = quant::bench;

int main() {
    qbe::StreamParams params;
    std::vector<qbe::Message> msgs = qbe::generate_stream(params);
    quant::book::OrderBook warm_book;
    std::size_t warm_trades = 0;
    // replay untimed for warmup
    for (const auto& msg : msgs) {
        warm_trades += qbe::apply(warm_book, msg).size();
    }
    
    std::size_t outer_trades = 0;
   
    // Outer timed loop - time for whole replay
    quant::book::OrderBook book_outer;
    const auto t0 = std::chrono::steady_clock::now();
    for (const auto& msg : msgs) {
        outer_trades += qbe::apply(book_outer, msg).size();
    }
    const auto t1 = std::chrono::steady_clock::now();

    std::vector<std::chrono::nanoseconds> samples;
    samples.reserve(msgs.size());
    std::size_t inner_trades = 0;

    quant::book::OrderBook book_inner;
    for (const auto& msg : msgs) {
        const auto t0_in = std::chrono::steady_clock::now();

        inner_trades += qbe::apply(book_inner, msg).size();

        const auto t1_in = std::chrono::steady_clock::now();
        samples.push_back(std::chrono::duration_cast<std::chrono::nanoseconds>(t1_in - t0_in));
    }

    if (warm_trades != outer_trades || outer_trades != inner_trades) {
        std::cerr << "trade totals differ: warm=" << warm_trades
                  << " batch=" << outer_trades
                  << " per-op=" << inner_trades << '\n';
        return 1;
    }

    const std::chrono::duration<double, std::nano> total = t1 - t0;
    const double batch_mean_ns = total.count() / msgs.size();

    std::sort(samples.begin(), samples.end());
    const auto p50 = samples[samples.size() / 2];
    const auto p99 = samples[samples.size() * 99 / 100];


    const auto t0_now = std::chrono::steady_clock::now();
    auto last = t0_now;
    for (std::size_t k = 0; k < msgs.size(); ++k)
        last = std::chrono::steady_clock::now();
    const std::chrono::duration<double, std::nano> clock_total = last - t0_now;
    const double clock_ns = clock_total.count() / msgs.size();

    std::cout << "messages:       " << msgs.size() << '\n'
              << "trades:         " << outer_trades << '\n'
              << "batch mean:     " << batch_mean_ns << " ns/op\n"
              << "per-op p50:     " << p50.count() << " ns\n"
              << "per-op p99:     " << p99.count() << " ns\n"
              << "clock overhead: " << clock_ns << " ns/call\n";
}
