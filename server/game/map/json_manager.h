#ifndef __JSON_MANAGER_H__
#define __JSON_MANAGER_H__

#include <fstream>
#include <optional>
#include <string>

#include <nlohmann/json.hpp>


using json = nlohmann::json;

class JsonManager {
public:
    JsonManager() = default;

    std::optional<json> load_json_from_path(const std::string& json_path);

    ~JsonManager() = default;
};

#endif  // __JSON_MANAGER_H__
