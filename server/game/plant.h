#ifndef __PLANT_H__
#define __PLANT_H__

#include "crop.h"

// lo mas probable sea una interfaz o clase abstracta
class Plant {
private:

    Crop crop;
    int days_grown = 0;
    int lost_water = 0;
    int times_watered_today = 0;
    int day_start = 0;


public:

    explicit Plant(const Crop& crop);
    bool ready_to_harvest() const;
    void advance_day();


    // bool water(/* now */);
    // bool needs_water(/* now */) const;
    // bool is_ready() const;

    // bool harvest();
   
};

#endif  // __PLANT_H__
