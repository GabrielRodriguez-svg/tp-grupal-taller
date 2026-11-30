#include "movement.h"

#include "common/protocol/game/direction.h"
#include "server/game/entity/position.h"

Movement::Movement() = default;

Position Movement::calculate_next_position(const Position& position, Direction direction,
                                           double speed) const {
    switch (direction) {
        case (Direction::NONE): {
            return position;
        }
        case (Direction::RIGHT): {
            auto x_target = position.get_x() + speed;
            return Position(x_target, position.get_y());
        }
        case (Direction::LEFT): {
            auto x_target = position.get_x() - speed;
            return Position(x_target, position.get_y());
        }
        case (Direction::DOWN): {
            auto y_target = position.get_y() + speed;
            return Position(position.get_x(), y_target);
        }
        case (Direction::UP): {
            auto y_target = position.get_y() - speed;
            return Position(position.get_x(), y_target);
        }

        default: {
            // sin dirección válida, devuelve la misma para no tirar error
            return position;
        }
    }
}
