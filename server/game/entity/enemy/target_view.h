#ifndef __TARGET_VIEW_H__
#define __TARGET_VIEW_H__

#include "common/protocol/game/game_operations.h"
#include "server/game/entity/position.h"

struct TargetView {
    EntityID entity;
    Position position;
};

#endif  // __TARGET_VIEW_H__
