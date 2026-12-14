#include "quant/pricing/black_scholes.hpp"
#include <limits>
#include <stdexcept>
#include <cmath>
#include <gtest/gtest.h>

namespace qp = quant::pricing;

namespace {

constexpr qp::BsInputs hull{.S0 = 42.0, .K = 40.0, .r = 0.10, .sigma = 0.20, .T = 0.5};
constexpr qp::BsInputs alt{.S0 = 100.0, .K = 110.0, .r = 0.15, .sigma = 0.30, .T = 0.9};

void run_parity_check(const qp::BsInputs& input) {
    const double c = qp::black_scholes_call(input.S0, input.K, input.r, input.sigma, input.T);
    const double p = qp::black_scholes_put(input.S0, input.K, input.r, input.sigma, input.T);
    const double rhs = input.S0 - input.K * std::exp(-input.r * input.T);

    EXPECT_NEAR(c - p, rhs, 1e-12);
}
} // namespace


TEST(BlackScholes, CallMatchesHull) {
    EXPECT_NEAR(qp::black_scholes_call(hull.S0, hull.K, hull.r, hull.sigma, hull.T), 4.76, 0.005);
}

TEST(BlackScholes, PutMatchesHull) {
    EXPECT_NEAR(qp::black_scholes_put(hull.S0, hull.K, hull.r, hull.sigma, hull.T), 0.81, 0.005);
}

TEST(BlackScholes, PutCallParity) {
    { SCOPED_TRACE("hull"); run_parity_check(hull); }
    { SCOPED_TRACE("alt");  run_parity_check(alt); }
}

TEST(BlackScholes, RejectsBadInputs) {
    constexpr double nan = std::numeric_limits<double>::quiet_NaN();

    EXPECT_THROW(qp::black_scholes_call(0.0,  40.0, 0.1, 0.2, 0.5), std::invalid_argument);  // S0
    EXPECT_THROW(qp::black_scholes_call(42.0, -1.0, 0.1, 0.2, 0.5), std::invalid_argument);  // K
    EXPECT_THROW(qp::black_scholes_call(42.0, 40.0, 0.1, 0.0, 0.5), std::invalid_argument);  // sigma
    EXPECT_THROW(qp::black_scholes_call(42.0, 40.0, 0.1, nan, 0.5), std::invalid_argument);  // NaN sigma
    EXPECT_THROW(qp::black_scholes_put (42.0, 40.0, 0.1, 0.2, -0.5), std::invalid_argument); // T, via put
}
