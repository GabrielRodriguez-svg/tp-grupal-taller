#include "plant.h"

#include <algorithm>
#include <memory>
#include <optional>

#include "common/constants.h"
#include "common/protocol/inventory/crop_type.h"
#include "common/protocol/inventory/seed_type.h"
#include "server/game/inventory/item/crop/crop.h"
#include "server/game/plant/quality_rules.h"

#include "crop_data.h"

Plant::Plant(const SeedType& type_) {
    type = static_cast<CropType>(type_);
    crop = crop_data(type);
}

Plant::Plant(const CropData& crop, const CropType& type): crop(crop), type(type) {}

int Plant::get_lost_water() const { return lost_water; }

CropType Plant::get_type() const { return type; }

int Plant::calculate_open_windows(int day_minutes_elapsed) const {

    if (crop.water_per_day <= 0) {
        return 0;
    }

    int window_length =
            DAY_LENGTH_MINUTES / crop.water_per_day;  // ventana de cada cuanto tiene que ser regada
    int open_windows = std::min(day_minutes_elapsed / window_length + 1, crop.water_per_day);
    return open_windows;
}

bool Plant::ready_to_harvest() const { return days_grown >= crop.days_to_harvest; }

void Plant::advance_day() {

    int missed_waterings = std::max(0, crop.water_per_day - times_watered_today);

    if (!ready_to_harvest() && !harvested_today) {
        lost_water += missed_waterings;
    }

    if (missed_waterings == 0) {
        days_grown += 1;
    }

    times_watered_today = 0;
    day_start += DAY_LENGTH_MINUTES;

    if (!ready_since.has_value() && ready_to_harvest()) {
        ready_since = day_start;
    }

    harvested_today = false;
}

bool Plant::needs_water(int now) const {

    if (ready_to_harvest()) {
        return false;
    }

    int day_minutes_elapsed = now - day_start;  // minutos desde que empezo el día

    // por si now es anterior al day start
    if (day_minutes_elapsed < 0) {
        return false;
    }

    int open_windows = calculate_open_windows(day_minutes_elapsed);

    return times_watered_today < open_windows;
}

bool Plant::is_watered(int now) const {
    if (ready_to_harvest()) {
        return false;  // lista para cosechar: el riego ya no importa
    }
    return times_watered_today > 0 && !needs_water(now);
}

bool Plant::water(int now) {
    if (!needs_water(now)) {
        return false;
    }

    int window_length = DAY_LENGTH_MINUTES / crop.water_per_day;
    int current_window_start = day_start + times_watered_today * window_length;
    water_delay += (now - current_window_start);

    times_watered_today += 1;
    return true;
}

int Plant::get_water_delay() const { return water_delay; }

std::optional<int> Plant::get_ready_since() const { return ready_since; }

int Plant::growth_stage() const {
    // cada cultivo tiene 6 sprites de crecimiento, menos la papa que tiene 7
    // mandamos etapa de 0 a 5 para que el cliente pueda dibujar el sprite correspondiente

    if (ready_to_harvest()) {
        return GROWTH_STAGES - 1;
    }

    int waterings_per_day = std::max(1, crop.water_per_day);
    int progress = days_grown * waterings_per_day + times_watered_today;
    int total = crop.days_to_harvest * waterings_per_day;

    int stage = progress * (GROWTH_STAGES - 1) / total;

    return std::min(stage, GROWTH_STAGES - 2);
}

double Plant::water_factor() const {

    int worst_case = crop.days_to_harvest * DAY_LENGTH_MINUTES;

    if (worst_case == 0 || crop.water_per_day == 0) {
        return 1.0;
    }

    int window = DAY_LENGTH_MINUTES / crop.water_per_day;
    int penalty =
            water_delay + lost_water * window;  // cada riego perdido cuenta como una ventana entera

    double factor = 1.0 - static_cast<double>(penalty) / worst_case;

    return std::clamp(factor, 0.0, 1.0);
}

std::unique_ptr<Crop> Plant::harvest(int now, double luck, const QualityRules& rules) {
    if (!ready_to_harvest() || is_finished()) {
        return nullptr;
    }

    int days_of_delay = (now - ready_since.value_or(0)) / DAY_LENGTH_MINUTES;

    double water_score = water_factor();
    double harvest_score = harvest_factor(days_of_delay, rules);

    double score = quality_score(water_score, harvest_score, luck, rules);

    auto quality = quality_from_score(score, rules);

    if (crop.regrow_days == 0) {
        finished = true;
    } else {
        crop.days_to_harvest =
                crop.regrow_days;  // solo debería entrar en el else si es una frutilla
        days_grown = 0;
        ready_since = std::nullopt;
        lost_water = 0;
        water_delay = 0;
        harvested_today = true;
    }

    return std::make_unique<Crop>(Crop(type, quality));
}

bool Plant::is_finished() const { return finished; }
