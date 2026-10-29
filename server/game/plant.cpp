#include "plant.h"

Plant::Plant(const Crop& crop): crop(crop){}

bool Plant::ready_to_harvest() const {
    return days_grown >= crop.days_to_harvest;    
}

void Plant::advance_day() {
    days_grown += 1;
}
