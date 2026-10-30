#ifndef __JSON_MANAGER_H__
#define __JSON_MANAGER_H__

#include <filesystem>
#include <fstream>
#include <optional>
#include <string>

#include <nlohmann/json.hpp>


using json = nlohmann::json;

class JsonManager {
public:
    JsonManager() = default;

    json load_json_from_path(const std::filesystem::path& path_to_json_file);

    ~JsonManager() = default;
};

#endif  // __JSON_MANAGER_H__
