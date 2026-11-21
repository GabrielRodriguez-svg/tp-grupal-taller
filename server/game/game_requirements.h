#ifndef __GAME_REQUIREMENTS_H__
#define __GAME_REQUIREMENTS_H__

#include <cstdint>
#include <string>
#include <utility>

#include "../../common/constants.h"
#include "../../common/map/map_info.h"
#include "entity/player/appearance.h"

struct CreateRequirements {
    std::string character_name;
    std::string game_name;
    MapID map_id;
    Appearance appearance;

    CreateRequirements(const std::string& char_name, const std::string& game_name,
                       const MapID& map_id, Appearance&& appear):
            character_name(char_name),
            game_name(game_name),
            map_id(map_id),
            appearance(std::move(appear)) {}
};

struct JoinRequirements {
    std::string character_name;
    std::string code;
    Appearance appearance;

    JoinRequirements(const std::string& char_name, const std::string& code_game,
                     Appearance&& appear):
            character_name(char_name), code(code_game), appearance(std::move(appear)) {}
};

struct ResumeRequirements {
    std::string character_name;
    GameID game_id;

    ResumeRequirements(const std::string& char_name, const GameID& game_id):
            character_name(char_name), game_id(game_id) {}
};

#endif  // __GAME_REQUIREMENTS_H__
