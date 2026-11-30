#ifndef __PRICE_CALCULATOR_H__
#define __PRICE_CALCULATOR_H__

#include <cstdint>

#include "common/loader/quality_config.h"
#include "common/protocol/inventory/quality.h"

// precio al que se vende un producto: precio base por el multiplicador de su calidad
uint16_t sale_price(uint16_t base_price, Quality quality, const QualityConfig& config);

#endif
