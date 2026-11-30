#include "merchant_names.h"

#include <algorithm>
#include <cctype>

std::optional<NpcType> merchant_from_name(const std::string& name) {
    std::string normalized_name = name;
    std::transform(
            normalized_name.begin(), normalized_name.end(), normalized_name.begin(),
            [](unsigned char character) { return static_cast<char>(std::tolower(character)); });

    if (normalized_name == "pierre") {
        return NpcType::PIERRE;
    }
    if (normalized_name == "clint") {
        return NpcType::CLINT;
    }
    if (normalized_name == "marnie") {
        return NpcType::MARNIE;
    }
    if (normalized_name == "robin") {
        return NpcType::ROBIN;
    }
    return std::nullopt;
}
