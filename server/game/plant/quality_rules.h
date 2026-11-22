#ifndef __QUALITY_RULES_H__
#define __QUALITY_RULES_H__

#include <algorithm>
#include <random>

#include "../../../common/protocol/inventory/quality.h"

// formula de calidad:
// puntaje = peso_riego * factor_riego + peso_cosecha * factor_cosecha + peso_suerte * suerte
// siendo peso_riego, peso_cosecha y peso_suerte la importancia que le damos a cada uno de estos
// y factor_riego, factor cosecha y suerte el valor obtenido del crecimiento de la planta y de
// random

struct QualityRules {
    double water_weight = 0.45;
    double harvest_weight = 0.45;
    double luck_weight = 0.10;
    int harvest_grace_days = 3;    // 3 dias de atraso en la cosecha hacen que el valor sea 0
    double level_tolerance = 0.9;  // fracción del multiplicador que alcanza para llegar al nivel
};

inline double roll_luck(std::mt19937& generator) {
    std::uniform_real_distribution<double> distribution(0.0, 1.0);
    return distribution(generator);
}

// score es el puntaje final de la cosecha
// está entre 0 y 1
inline Quality quality_from_score(double score, const QualityRules& rules = QualityRules{}) {

    double value = score * quality_multiplier(Quality::Perfect);  // de 0 a 8

    for (Quality level:
         {Quality::Perfect, Quality::Incredible, Quality::Excellent, Quality::Good}) {

        if (value >= quality_multiplier(level) *
                             rules.level_tolerance) {  // tolerancia 0.9. Si el valor entra en ese
                                                       // rango, es esa calidad
            return level;
        }
    }
    return Quality::Base;
}

inline double harvest_factor(int days_late, const QualityRules& rules = QualityRules{}) {

    double harvest_grace_days = static_cast<double>(rules.harvest_grace_days);

    double lateness = static_cast<double>(days_late);

    if (rules.harvest_grace_days == 0) {
        if (days_late <= 0) {
            return 1.0;
        }
        return 0.0;
    }

    double value = 1 - lateness / harvest_grace_days;

    return std::clamp(value, 0.0, 1.0);
}

inline double quality_score(double water, double harvest, double luck,
                            const QualityRules& rules = QualityRules{}) {

    double score = rules.water_weight * water + rules.harvest_weight * harvest +
                   rules.luck_weight * luck;

    return std::clamp(score, 0.0, 1.0);
}


#endif  // __QUALITY_RULES_H__
