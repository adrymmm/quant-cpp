#include <gtest/gtest.h>
#include <cmath>
#include "quant/pricing/greeks.hpp"

namespace qp = quant::pricing;

namespace {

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
