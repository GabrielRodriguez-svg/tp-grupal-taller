#ifndef __PLANT_H__
#define __PLANT_H__

#include <algorithm>
#include <memory>
#include <optional>
#include <utility>

#include "../../../common/constants.h"
#include "../inventory/item/crop/crop.h"
#include "../inventory/item/seed/seed.h"

#include "crop_data.h"
#include "quality_rules.h"

// mas adelante decidimos la herencia
class Plant {
private:
    CropData crop;
    CropType type;
    int times_watered_today = 0;
    int days_grown =
            0;  // cuenta dias de crecimiento efectivo, los dias en los que se cumplió con el riego
    int lost_water = 0;
    int day_start = 0;
    int water_delay =
            0;  // el tiempo que se tardó en regar a la planta una vez que necesitaba riego
    std::optional<int> ready_since;
    bool finished = false;
    bool harvested_today = false;  // se cosechó en el dia actual
                                   // sirve para el regrow de la frutilla

    int calculate_open_windows(int day_minutes_elapsed) const;

public:
    explicit Plant(const SeedType& type_);

    explicit Plant(const CropData& crop, const CropType& type);

    int get_lost_water() const;

    CropType get_type() const;

    bool ready_to_harvest() const;

    void advance_day();

    bool needs_water(int now) const;

    bool is_watered(int now) const;

    bool water(int now);

    int get_water_delay() const;

    std::optional<int> get_ready_since() const;

    int growth_stage() const;  // calcula la etapa del crecimiento usando los datos de plant

    double water_factor() const;

    std::unique_ptr<Crop> harvest(int now, double luck, const QualityRules& rules = QualityRules{});

    bool is_finished() const;
};

#endif  // __PLANT_H__
