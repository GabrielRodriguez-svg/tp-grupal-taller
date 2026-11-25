#ifndef __CENTER_STATE_H__
#define __CENTER_STATE_H__


#include <utility>
#include <vector>

#include "common/center_state/game_sets.h"

struct CenterStateDTO {
    std::vector<std::pair<SetType, bool>> all_sets;

    explicit CenterStateDTO(std::vector<std::pair<SetType, bool>>&& all_sets):
            all_sets(std::move(all_sets)) {}
};

#endif  // __CENTER_STATE_H__
