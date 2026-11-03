#ifndef __OPERATIONS_H__
#define __OPERATIONS_H__

#include <cstdint>

enum class Operation : uint8_t {
    join_game = 0x01,
    list_games = 0x02,
    list_maps = 0x03,
    create_game = 0x04
};


#endif  // __OPERATIONS
