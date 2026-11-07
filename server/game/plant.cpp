#include "plant.h"
#include "../../common/constants.h"

#include <algorithm>

Plant::Plant(const Crop& crop): crop(crop) {}

int Plant::get_lost_water() const {
    return lost_water;
}

int Plant::calculate_open_windows(int day_minutes_elapsed) const {

    if (crop.water_per_day <= 0) { return 0; }

    int window_length = DAY_LENGTH_MINUTES / crop.water_per_day;  // ventana de cada cuanto tiene que ser regada
    int open_windows = std::min(day_minutes_elapsed / window_length + 1, crop.water_per_day);
    return open_windows;
}

bool Plant::ready_to_harvest() const {
    return days_grown >= crop.days_to_harvest;    
}

void Plant::advance_day() {

    int missed_waterings = std::max(0, crop.water_per_day - times_watered_today);

    lost_water += missed_waterings;

    if (missed_waterings == 0) { days_grown += 1; }

    times_watered_today = 0;
    day_start += DAY_LENGTH_MINUTES;
}

bool Plant::needs_water(int now) const {
    
    int day_minutes_elapsed = now - day_start; // minutos desde que empezo el día
    
    // por si now es anterior al day start
    if (day_minutes_elapsed < 0) {
        return false;
    }
    
    int open_windows = calculate_open_windows(day_minutes_elapsed);

    return times_watered_today < open_windows;
}

bool Plant::water(int now) {
    if (!needs_water(now)){ 
        return false;
    }
    
    int window_length = DAY_LENGTH_MINUTES / crop.water_per_day;
    int current_window_start = day_start + times_watered_today * window_length;
    water_delay += (now - current_window_start);
    
    times_watered_today += 1;
    return true;
}

int Plant::get_water_delay() const {
    return water_delay;
}