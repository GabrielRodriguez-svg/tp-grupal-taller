#include "json_manager.h"


std::optional<json> JsonManager::load_json_from_path(const std::string& file_path) {
    std::ifstream file(file_path);
    if (!file.is_open()) {
        return std::nullopt;
    }

    try {
        json j = json::parse(file);
        return j;
    } catch (const json::parse_error& e) {
        return std::nullopt;
    }
}
