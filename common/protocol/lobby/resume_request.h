#ifndef __RESUME_REQUEST_H__
#define __RESUME_REQUEST_H__

#include <string>

#include "../../constants.h"

struct ResumeRequestDTO {
    GameID game_id;
    std::string character_name;

    ResumeRequestDTO(const GameID& game_id, const std::string& character_name):
            game_id(game_id), character_name(character_name) {}
};


#endif  // __RESUME_REQUEST_H__
