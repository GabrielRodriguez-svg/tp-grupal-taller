#ifndef __JOIN_REQUEST_H__
#define __JOIN_REQUEST_H__

#include <string>
#include <utility>

#include "appearance_dto.h"

struct JoinRequestDTO {
    std::string code;
    std::string character_name;
    AppearanceDTO appearance;

    JoinRequestDTO(const std::string& code, const std::string& character_name,
                   AppearanceDTO&& appearance):
            code(code), character_name(character_name), appearance(std::move(appearance)) {}
};

#endif  // __JOIN_REQUEST_H__
