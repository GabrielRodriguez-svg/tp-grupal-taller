#include "enemy.h"

#include "common/entity/entity_kind.h"

EntityKind Enemy::get_kind() const { return EntityKind::ENEMY; }
