#ifndef __PLANT_H__
#define __PLANT_H__

#include <algorithm>
#include <optional>

#include "../../../common/constants.h"

#include "crop_data.h"
#include "quality_rules.h"

// mas adelante decidimos la herencia
class Plant {
private:
    CropData crop;
    int times_watered_today = 0;
    int days_grown =
            0;  // cuenta dias de crecimiento efectivo, los dias en los que se cumplió con el riego
    int lost_water = 0;
    int day_start = 0;
    int water_delay =
            0;  // el tiempo que se tardó en regar a la planta una vez que necesitaba riego
    std::optional<int> ready_since;

    int calculate_open_windows(int day_minutes_elapsed) const;

public:
    explicit Plant(const CropData& crop);
    int get_lost_water() const;
    bool ready_to_harvest() const;
    void advance_day();
    bool needs_water(int now) const;
    bool water(int now);
    int get_water_delay() const;
    std::optional<int> get_ready_since() const;
    int growth_stage() const;  // calcula la etapa del crecimiento usando los datos de plant


    // penalización = water_delay + lost_water * window_length
    // peor_caso    = days_to_harvest * DAY_LENGTH_MINUTES   (water_per_day * days_to_harvest riegos, cada uno de una ventana)
    // factor_riego = clamp(1 - penalización / peor_caso, 0, 1)
    double water_factor() const;    

    // std::optional<Quality> harvest(int now, double luck, const QualityRules& rules = QualityRules{});
};

#endif  // __PLANT_H__
