#pragma once
#include "quant/pricing/black_scholes.hpp"
#include <stdexcept>
#include <format>
#include <cmath>
#include <numbers>

namespace quant::pricing::detail {

inline void validate(const BsInputs& inputs) {
    if(!(inputs.S0 > 0.0))    throw std::invalid_argument(std::format("S0 must be >0, got {}", inputs.S0));
    if(!(inputs.K > 0.0))     throw std::invalid_argument(std::format("K must be >0, got {}", inputs.K));
    if(!(inputs.sigma > 0.0)) throw std::invalid_argument(std::format("sigma must be >0, got {}", inputs.sigma));
    if(!(inputs.T > 0.0))     throw std::invalid_argument(std::format("T must be >0, got {}", inputs.T));
}
struct D1D2 {
    double d1;
    double d2;
};

inline double norm_cdf(double value) {
   return 0.5 * std::erfc(-value * (1.0 / std::numbers::sqrt2));
}

inline double norm_pdf(double value) {
    return std::numbers::inv_sqrtpi / std::numbers::sqrt2 * std::exp(-0.5 * value * value);
    
}

inline D1D2 calc_d1_d2(const BsInputs& inputs) {
    validate(inputs);

    const double vol_sqrt_t = inputs.sigma * std::sqrt(inputs.T);
    const double d1 = (std::log(inputs.S0 / inputs.K) + ((inputs.r + ((inputs.sigma * inputs.sigma ) / 2)) * inputs.T) ) / vol_sqrt_t;
    const double d2 = d1 - vol_sqrt_t;

    return D1D2{d1, d2};
}

} // namespace quant::pricing::detail
