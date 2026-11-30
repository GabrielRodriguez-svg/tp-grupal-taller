#include "price_calculator.h"

#include <cmath>

namespace {

double multiplier_of(Quality quality, const QualityConfig& config) {
    switch (quality) {
        case Quality::Base:
            return config.base_multiplier;
        case Quality::Good:
            return config.good_multiplier;
        case Quality::Excellent:
            return config.excellent_multiplier;
        case Quality::Incredible:
            return config.incredible_multiplier;
        case Quality::Perfect:
            return config.perfect_multiplier;
    }
    return config.base_multiplier;
}

}  // namespace


uint16_t sale_price(uint16_t base_price, Quality quality, const QualityConfig& config) {
    return static_cast<uint16_t>(std::lround(base_price * multiplier_of(quality, config)));
}
