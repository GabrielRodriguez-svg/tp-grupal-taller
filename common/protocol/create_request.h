#ifndef __CREATE_REQUEST_H__
#define __CREATE_REQUEST_H__

#include <cstdint>
#include <string>
#include <utility>
#include <vector>

#include "../map/map_info.h"

#include "appearance_dto.h"
#include "lobby_protocol.h"

struct CreateRequestDTO {
    std::string game_name;
    std::string character_name;
    MapID map_id;
    AppearanceDTO appearance;

    CreateRequestDTO(std::string&& game_name, std::string&& character_name, MapID&& map_id,
                     AppearanceDTO&& appearance):
            game_name(std::move(game_name)),
            character_name(std::move(character_name)),
            map_id(std::move(map_id)),
            appearance(std::move(appearance)) {}
};

#endif  // __CREATE_REQUEST_H__
