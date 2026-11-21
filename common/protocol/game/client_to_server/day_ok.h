#ifndef __DAY_OK__
#define __DAY_OK__

#include "../game_operations.h"

namespace ClientOp {
struct DayOkDTO {
    ClientOp::GameOperations operation;

    explicit DayOkDTO(const ClientOp::GameOperations& oper): operation(oper) {}
};
}  // namespace ClientOp

#endif  // __DAY_OK__
