#include "quant/pricing/greeks.hpp"
#include "quant/pricing/detail/bs_common.hpp"
#include <cmath>

namespace quant::pricing {

Greeks bs_greeks(const BsInputs& inputs, OptionType type) {
    Greeks res;
    const auto [d1, d2] = detail::calc_d1_d2(inputs);
    const auto phi_d1 = detail::norm_pdf(d1);
    const auto root_T = std::sqrt(inputs.T);
    const auto pv_strike = inputs.K * std::exp(-inputs.r * inputs.T);
    const auto theta_term = -(inputs.S0 * phi_d1 * inputs.sigma) / (2 * root_T);

    // gamma and vega same for both put and call
    res.gamma = phi_d1 / (inputs.S0 * inputs.sigma * root_T);
    res.vega = inputs.S0 * root_T * phi_d1;

    switch (type) {
        case OptionType::Call:
            res.delta = detail::norm_cdf(d1);
            res.theta = theta_term - (inputs.r * pv_strike * detail::norm_cdf(d2));
            res.rho = inputs.T * pv_strike * detail::norm_cdf(d2);
            break;
        case OptionType::Put:
            res.delta = detail::norm_cdf(d1) - 1.0;
            res.theta =  theta_term + (inputs.r * pv_strike * detail::norm_cdf(-d2));
            res.rho = -inputs.T * pv_strike * detail::norm_cdf(-d2);
            break;
    }
    return res;
}

}
