#include "tile_codec.h"

#include <algorithm>
#include <charconv>
#include <fstream>
#include <stdexcept>

#include <nlohmann/json.hpp>

void TileCodec::load_from_json(const std::string& json_path) {
    std::ifstream file(json_path);
    if (!file.is_open()) {
        throw std::runtime_error("No se pudo abrir el archivo de tilesets: " + json_path);
    }

    nlohmann::json data = nlohmann::json::parse(file);

    tilesets_.clear();
    id_to_index_.clear();
    next_base_id_ = 1;

    for (const auto& ts: data.at("tilesets")) {
        TilesetInfo info{.id = ts.at("id").get<std::string>(),
                         .image = ts.at("image").get<std::string>(),
                         .tile_size = ts.at("tileSize").get<uint32_t>(),
                         .columns = ts.at("columns").get<uint32_t>(),
                         .rows = ts.at("rows").get<uint32_t>(),
                         .base_id = next_base_id_};

        id_to_index_[info.id] = tilesets_.size();
        next_base_id_ += info.columns * info.rows;
        tilesets_.push_back(std::move(info));
    }
}

uint32_t TileCodec::encode(std::string_view ref) const {
    if (ref == "EMPTY")
        return 0;

    const size_t colon = ref.find(':');
    size_t comma = ref.find(',', colon + 1);
    if (colon == std::string_view::npos || colon == 0 || comma == std::string_view::npos ||
        comma == colon + 1 || comma + 1 == ref.size()) {
        throw std::invalid_argument("Formato de tile invalido: " + std::string(ref));
    }

    std::string tileset_id(ref.substr(0, colon));
    uint32_t x = 0;
    uint32_t y = 0;

    auto res_x = std::from_chars(ref.data() + colon + 1, ref.data() + comma, x);
    auto res_y = std::from_chars(ref.data() + comma + 1, ref.data() + ref.size(), y);
    if (res_x.ec != std::errc() || res_x.ptr != ref.data() + comma || res_y.ec != std::errc() ||
        res_y.ptr != ref.data() + ref.size() ||
        ref.find(',', comma + 1) != std::string_view::npos) {
        throw std::invalid_argument("Coordenadas no numericas en: " + std::string(ref));
    }

    auto it = id_to_index_.find(tileset_id);
    if (it == id_to_index_.end()) {
        throw std::out_of_range("Tileset desconocido: " + tileset_id);
    }

    const auto& ts = tilesets_[it->second];
    if (x >= ts.columns || y >= ts.rows) {
        throw std::out_of_range("Coordenada fuera de rango en: " + std::string(ref));
    }

    return ts.base_id + (y * ts.columns + x);
}

DecodedTile TileCodec::decode(uint32_t id) const {
    if (id == 0)
        return {nullptr, 0, 0};
    if (id >= next_base_id_) {
        throw std::out_of_range("Tile ID fuera de rango: " + std::to_string(id));
    }

    auto it =
            std::upper_bound(tilesets_.begin(), tilesets_.end(), id,
                             [](uint32_t val, const TilesetInfo& ts) { return val < ts.base_id; });
    const auto& ts = *std::prev(it);

    uint32_t local = id - ts.base_id;
    return {&ts, local % ts.columns, local / ts.columns};
}

std::string TileCodec::decode_string(uint32_t id) const {
    DecodedTile d = decode(id);
    if (!d.tileset)
        return "";
    return d.tileset->id + ":" + std::to_string(d.x) + "," + std::to_string(d.y);
}
