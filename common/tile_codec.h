#ifndef TILE_CODEC_H
#define TILE_CODEC_H

#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

struct TilesetInfo {
    std::string id;
    std::string image;
    uint32_t tile_size;
    uint32_t columns;
    uint32_t rows;
    uint32_t base_id;
};

struct DecodedTile {
    const TilesetInfo* tileset;  // id == 0 (EMPTY TILE)
    uint32_t x;
    uint32_t y;
};

class TileCodec {
public:
    void load_from_json(const std::string& json_path);

    // Server: "dirt_path:3,5" -> unique uint32_t
    uint32_t encode(std::string_view ref) const;

    // Client: uint32_t -> tileset info & coords (x, y)
    DecodedTile decode(uint32_t id) const;

    // Client: uint32_t -> "dirt_path:3,5"
    std::string decode_string(uint32_t id) const;

    const std::vector<TilesetInfo>& tilesets() const { return tilesets_; }

private:
    std::vector<TilesetInfo> tilesets_;
    std::unordered_map<std::string, size_t> id_to_index_;
    uint32_t next_base_id_ = 1;  // 0 -> EMPTY TILE
};

#endif  // TILE_CODEC_H
