#include "merchant_names.h"

std::optional<NpcType> merchant_from_name(const std::string& name) {
    if (name == "pierre") {
        return NpcType::PIERRE;
    }
    if (name == "clint") {
        return NpcType::CLINT;
    }
    if (name == "marnie") {
        return NpcType::MARNIE;
    }
    if (name == "robin") {
        return NpcType::ROBIN;
    }
    return std::nullopt;
}
