#include "day_cycle.h"

#include <algorithm>
#include <set>
#include <string>

#include "../../../common/constants.h"


bool DayCycle::all_tracked_are_in(const std::set<std::string>& group) const {
    if (players.empty()) {
        return false;
    }

    return std::all_of(players.begin(), players.end(),
                       [&group](const std::string& name) { return group.count(name) != 0; });
}

void DayCycle::track_player(const std::string& name) { players.insert(name); }

void DayCycle::set_unconscious(const std::string& name) {
    if (players.count(name) == 0) {
        return;
    }
    unconscious.insert(name);
}

bool DayCycle::all_unconscious() const { return all_tracked_are_in(unconscious); }

bool DayCycle::day_over(int minute_of_day) const {
    if (minute_of_day >= DAY_LENGTH_MINUTES || all_unconscious()) {
        return true;
    }
    return false;
}

void DayCycle::give_ok(const std::string& name) {
    if (players.count(name) == 0) {
        return;
    }
    ok.insert(name);
}

bool DayCycle::all_ok() const { return all_tracked_are_in(ok); }

// cuando se desconecta se pierde su registro de si estaba inconsciente
// entonces cuando vuelva Game tendría que consultar a vitals.is_unconscious()
// y volver a marcarlo como inconsciente de ser necesario
void DayCycle::untrack_player(const std::string& name) {
    players.erase(name);
    unconscious.erase(name);
    ok.erase(name);
    in_bed.erase(name);
}

void DayCycle::set_in_bed(const std::string& name, bool value) {
    if (players.count(name) == 0) {
        return;
    }
    if (value) {
        in_bed.insert(name);
    } else {
        in_bed.erase(name);
    }
}

bool DayCycle::slept_in_bed(const std::string& name) const {
    if (players.count(name) == 0) {
        return false;
    }
    if (in_bed.count(name) && unconscious.count(name) == 0) {
        return true;
    }
    return false;
}

void DayCycle::start_new_day() {
    unconscious.clear();
    ok.clear();
    in_bed.clear();
}

int DayCycle::tracked_count() const { return static_cast<int>(players.size()); }

int DayCycle::ok_count() const { return static_cast<int>(ok.size()); }
