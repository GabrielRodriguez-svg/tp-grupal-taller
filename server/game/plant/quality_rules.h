#ifndef __QUALITY_RULES_H__
#define __QUALITY_RULES_H__

#include "../../../common/protocol/inventory/quality.h"


// formula de calidad:
// puntaje = peso_riego * factor_riego + peso_cosecha * factor_cosecha + peso_suerte * suerte
// siendo peso_riego, peso_cosecha y peso_suerte la importancia que le damos a cada uno de estos
// y factor_riego, factor cosecha y suerte el valor obtenido del crecimiento de la planta y de random

struct QualityRules {
    double water_weight = 0.45;
    double harvest_weight = 0.45;
    double luck_weight = 0.10;
    int harvest_grace_days = 3;     // 3 dias de atraso en la cosecha hacen que el valor sea 0
    double level_tolerance = 0.9;   // fracción del multiplicador que alcanza para llegar al nivel
};

inline Quality quality_from_score(double score, const QualityRules& rules = QualityRules{}) {

    double value = score * quality_multiplier(Quality::Perfect);  // de 0 a 8
    
    for (Quality level: {Quality::Perfect, Quality::Incredible, Quality::Excellent, Quality::Good}) {
    
        if (value >= quality_multiplier(level) * rules.level_tolerance) { // tolerancia 0.9. Si el valor entra en ese rango, 
                                                                          // es esa calidad
            return level;
        }
    
    }
    return Quality::Base;

}

#endif  // __QUALITY_RULES_H__
