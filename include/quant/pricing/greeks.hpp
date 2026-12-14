#pragma once
#include "quant/pricing/black_scholes.hpp"

namespace quant::pricing {

enum class OptionType { Call, Put };

// Black–Scholes Greeks for a European option, no dividends.
// Raw partial derivatives per unit of input:
//   delta = dV/dS, gamma = d2V/dS2,
//   theta = dV/dt per year (calendar time; usually negative),
//   vega  = dV/dsigma per 1.0 of vol (divide by 100 for per vol point),
//   rho   = dV/dr per 1.0 of rate (divide by 100 for per 1%).
struct Greeks {
    double delta{}, gamma{}, theta{}, vega{}, rho{};
};


// Closed-form Black–Scholes Greeks for a call or put.
// Throws std::invalid_argument unless S0, K, sigma, T > 0.
[[nodiscard]] Greeks bs_greeks(const BsInputs& inputs, OptionType type);

} // namespace quant::pricing
