#include "save_store.h"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>

namespace fs = std::filesystem;

namespace {

constexpr std::string_view PREFIX = "partida_";
constexpr std::string_view EXTENSION = ".json";

std::string file_name(uint32_t game_id) {
    return std::string(PREFIX) + std::to_string(game_id) + std::string(EXTENSION);
}

// "partida_12.json" -> 12. Si el nombre no tiene esa forma, no es una partida nuestra
std::optional<uint32_t> id_from_file_name(const std::string& name) {
    const bool has_shape =
            name.size() > PREFIX.size() + EXTENSION.size() &&
            name.compare(0, PREFIX.size(), PREFIX) == 0 &&
            name.compare(name.size() - EXTENSION.size(), EXTENSION.size(), EXTENSION) == 0;
    if (!has_shape) {
        return std::nullopt;
    }
    const std::string digits =
            name.substr(PREFIX.size(), name.size() - PREFIX.size() - EXTENSION.size());
    const bool only_digits = std::all_of(digits.begin(), digits.end(),
                                         [](unsigned char c) { return std::isdigit(c); });
    if (!only_digits || digits.size() > 9) {
        return std::nullopt;
    }
    return static_cast<uint32_t>(std::stoul(digits));
}

}  // namespace


SaveStore::SaveStore(fs::path directory): directory(std::move(directory)) {}

void SaveStore::save(uint32_t game_id, const SavedGame& game) const {
    fs::create_directories(directory);
    const fs::path final_path = directory / file_name(game_id);
    fs::path temp_path = final_path;
    temp_path += ".tmp";

    // se escribe en un archivo aparte y después se renombra: si el servidor se cae a mitad
    // de la escritura, la partida anterior sigue entera en vez de quedar a medias
    {
        std::ofstream out(temp_path, std::ios::trunc);
        out << saved_game_to_json(game);
        out.flush();
        if (!out) {
            throw std::runtime_error("no se pudo escribir " + temp_path.string());
        }
    }
    fs::rename(temp_path, final_path);
}

std::map<uint32_t, SavedGame> SaveStore::load_all() const {
    std::map<uint32_t, SavedGame> games;

    std::error_code error;
    if (!fs::is_directory(directory, error)) {
        return games;
    }

    for (const auto& entry: fs::directory_iterator(directory)) {
        const auto id = id_from_file_name(entry.path().filename().string());
        if (!id) {
            continue;
        }
        std::ifstream file(entry.path());
        std::stringstream content;
        content << file.rdbuf();
        try {
            games.emplace(*id, saved_game_from_json(content.str()));
        } catch (const std::runtime_error&) {
            // archivo dañado se saltea para que una partida rota no impida arrancar el servidor
        }
    }
    return games;
}
