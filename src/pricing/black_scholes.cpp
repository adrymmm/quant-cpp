#include "quant/pricing/black_scholes.hpp"
#include "quant/pricing/detail/bs_common.hpp"
#include <cmath>

namespace quant::pricing {

double black_scholes_call(double S0, double K, double r, double sigma, double T) {
    const auto [d1, d2] = detail::calc_d1_d2(BsInputs{S0, K, r, sigma, T});
    return S0 * detail::norm_cdf(d1) - K * std::exp(-r * T) * detail::norm_cdf(d2);
}

double black_scholes_put(double S0, double K, double r, double sigma, double T) {
    const auto [d1, d2] = detail::calc_d1_d2(BsInputs{S0, K, r, sigma, T});
    return K * std::exp(-r * T) * detail::norm_cdf(-d2) - S0 * detail::norm_cdf(-d1);
}

} // namespace quant::pricing
