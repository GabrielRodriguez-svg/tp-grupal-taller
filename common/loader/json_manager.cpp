#include "json_manager.h"

#include <filesystem>
#include <fstream>

#include "file_error.h"
#include "json_error.h"


json JsonManager::load_json_from_path(const std::filesystem::path& path_fo_json_file) {
    std::ifstream file(path_fo_json_file);
    if (!file.is_open()) {
        throw FileError();
    }

    try {
        json j = json::parse(file);
        return j;
    } catch (const json::parse_error& e) {
        throw JsonError(path_fo_json_file.string());
    }
}
