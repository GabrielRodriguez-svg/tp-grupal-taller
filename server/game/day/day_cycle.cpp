#include "day_cycle.h"

void DayCycle::track_player(const std::string& name) {
    players.insert(name);
}

void DayCycle::set_unconscious(const std::string& name) {
    if (players.count(name) == 0){
        return;
    }
    unconscious.insert(name);
}

bool DayCycle::all_unconscious() const {
    if (players.empty()){
        return false;
    }
    for (const std::string& name: players) {
        if (unconscious.count(name) == 0) {
            return false;
        }
    }
    return true;
}

