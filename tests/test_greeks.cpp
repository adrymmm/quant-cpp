#include <gtest/gtest.h>
#include <stdexcept>
#include <algorithm>
#include <cmath>
#include "quant/pricing/greeks.hpp"
#include "quant/pricing/black_scholes.hpp"

namespace qp = quant::pricing;

namespace {

double price(const qp::BsInputs& in, qp::OptionType type) {
    switch (type) {
        case qp::OptionType::Call:
            return qp::black_scholes_call(in.S0, in.K, in.r, in.sigma, in.T);
        case qp::OptionType::Put:
            return qp::black_scholes_put(in.S0, in.K, in.r, in.sigma, in.T);
    }
    throw std::invalid_argument("unknown OptionType");
}

constexpr qp::BsInputs hull{.S0 = 42.0, .K = 40.0, .r = 0.10, .sigma = 0.20, .T = 0.5};
constexpr qp::BsInputs alt{.S0 = 100.0, .K = 110.0, .r = 0.15, .sigma = 0.30, .T = 0.9};

void run_parity_check(const qp::BsInputs& input) {
    const qp::Greeks c = qp::bs_greeks(input, qp::OptionType::Call);
    const qp::Greeks p = qp::bs_greeks(input, qp::OptionType::Put);
    const double pv_strike = input.K * std::exp(-input.r * input.T);

    EXPECT_NEAR(c.delta - p.delta, 1.0, 1e-12);
    EXPECT_NEAR(c.gamma - p.gamma, 0.0, 1e-12);
    EXPECT_NEAR(c.vega - p.vega, 0.0, 1e-12);
    EXPECT_NEAR(c.rho - p.rho, input.T * pv_strike, 1e-12);
    EXPECT_NEAR(c.theta - p.theta, -input.r * pv_strike, 1e-12);
}

} // namespace

TEST(Greeks, PutCallParity) {
    { SCOPED_TRACE("hull"); run_parity_check(hull); }
    { SCOPED_TRACE("alt");  run_parity_check(alt); }
}

TEST(Greeks, DeltaMatchesCentralDifference) {
    const qp::BsInputs base{.S0 = 49.0, .K = 50.0, .r = 0.05,
                            .sigma = 0.20, .T = 0.3846};
    const double h = 1e-5 * base.S0;
    const double tol = 1e-8;

    for (auto type : {qp::OptionType::Call, qp::OptionType::Put}) {
        SCOPED_TRACE(type == qp::OptionType::Call ? "call" : "put");

        qp::BsInputs up = base, down = base;
        up.S0 += h;
        down.S0 -= h;

        // First difference
        // f'(x) = f(x + h) - f(x - h) / 2h
        const double numeric = (price(up, type) - price(down, type)) / (2 * h);
        const double analytic = qp::bs_greeks(base, type).delta;

        EXPECT_NEAR(analytic, numeric, tol);
    }
}


TEST(Greeks, GammaMatchesCentralDifference) {
    const qp::BsInputs base{.S0 = 49.0, .K = 50.0, .r = 0.05,
                            .sigma = 0.20, .T = 0.3846};
    const double h = 1e-4 * base.S0;
    // looser than delta
    const double tol = 1e-6;

    for (auto type : {qp::OptionType::Call, qp::OptionType::Put}) {
        SCOPED_TRACE(type == qp::OptionType::Call ? "call" : "put");

        qp::BsInputs up = base, down = base;
        up.S0 += h;
        down.S0 -= h;

        // Second difference
        // f''(x) = f(x + h) - 2f(x) + f(x - h) / h^2
        const double numeric = (price(up, type) - 2*price(base, type) + price(down, type)) / (h * h);
        const double analytic = qp::bs_greeks(base, type).gamma;

        EXPECT_NEAR(analytic, numeric, tol);
    }
}

TEST(Greeks, VegaMatchesCentralDifference) {
    const qp::BsInputs base{.S0 = 49.0, .K = 50.0, .r = 0.05,
                            .sigma = 0.20, .T = 0.3846};
    const double h = 1e-5 * base.sigma;
    // more lenient tolerance
    const double tol = 1e-6;

    for (auto type : {qp::OptionType::Call, qp::OptionType::Put}) {
        SCOPED_TRACE(type == qp::OptionType::Call ? "call" : "put");

        qp::BsInputs up = base, down = base;
        // bump sigma
        up.sigma += h;
        down.sigma -= h;

        // First difference
        // f'(x) = f(x + h) - f(x - h) / 2h
        const double numeric = (price(up, type) - price(down, type)) / (2 * h);
        const double analytic = qp::bs_greeks(base, type).vega;

        EXPECT_NEAR(analytic, numeric, tol);
    }
}

TEST(Greeks, RhoMatchesCentralDifference) {
    const qp::BsInputs base{.S0 = 49.0, .K = 50.0, .r = 0.05,
                            .sigma = 0.20, .T = 0.3846};
    // guard division by zero
    const double h = 1e-5 * std::max(std::abs(base.r), 1.0);
    // more lenient tolerance
    const double tol = 1e-6;

    for (auto type : {qp::OptionType::Call, qp::OptionType::Put}) {
        SCOPED_TRACE(type == qp::OptionType::Call ? "call" : "put");

        qp::BsInputs up = base, down = base;
        // bump r
        up.r += h;
        down.r -= h;

        // First difference
        // f'(x) = f(x + h) - f(x - h) / 2h
        const double numeric = (price(up, type) - price(down, type)) / (2 * h);
        const double analytic = qp::bs_greeks(base, type).rho;

        EXPECT_NEAR(analytic, numeric, tol);
    }
}

TEST(Greeks, ThetaMatchesCentralDifference) {
    const qp::BsInputs base{.S0 = 49.0, .K = 50.0, .r = 0.05,
                            .sigma = 0.20, .T = 0.3846};
    const double h = 1e-5 * base.T;
    const double tol = 1e-8;

    for (auto type : {qp::OptionType::Call, qp::OptionType::Put}) {
        SCOPED_TRACE(type == qp::OptionType::Call ? "call" : "put");

        qp::BsInputs up = base, down = base;
        up.T += h;
        down.T -= h;

        // First difference
        // f'(x) = f(x + h) - f(x - h) / 2h
        const double numeric = -(price(up, type) - price(down, type)) / (2 * h);
        const double analytic = qp::bs_greeks(base, type).theta;

        EXPECT_NEAR(analytic, numeric, tol);
    }
}

TEST(Greeks, ThrowsOnInvalidInputs) {
    qp::BsInputs bad{.S0 = 49.0, .K = 50.0, .r = 0.05,
                     .sigma = 0.0, .T = 0.3846};
    EXPECT_THROW(static_cast<void>(qp::bs_greeks(bad, qp::OptionType::Call)),
             std::invalid_argument);
}
