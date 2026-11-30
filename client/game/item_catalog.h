#ifndef CLIENT_GAME_ITEM_CATALOG_H_
#define CLIENT_GAME_ITEM_CATALOG_H_

#include <cstdint>
#include <optional>
#include <unordered_map>

#include <SDL2pp/SDL2pp.hh>

#include "common/protocol/game/server_to_client/server_msg.h"

/*
    Sprites de los items del juego. Traduce (item_type, subtype, quality) del protocolo a la
    textura y el recorte que se dibujan.
*/
class ItemCatalog {
public:
    struct Sprite {
        SDL2pp::Texture* texture;
        SDL2pp::Rect source;
    };

private:
    std::unordered_map<uint8_t, SDL2pp::Texture> tools;
    std::unordered_map<uint8_t, SDL2pp::Texture> products;
    SDL2pp::Texture crops_sheet;
    SDL2pp::Texture ores_sheet;
    SDL2pp::Texture chest;
    SDL2pp::Texture furniture_sheet;

    static Sprite whole_sprite(SDL2pp::Texture& texture);

    std::optional<Sprite> tool_sprite(uint8_t subtype);
    std::optional<Sprite> product_sprite(uint8_t subtype);
    std::optional<Sprite> plant_sprite(uint8_t column, uint8_t subtype);
    std::optional<Sprite> ore_sprite(uint8_t subtype);
    std::optional<Sprite> decoration_sprite(uint8_t subtype);

public:
    explicit ItemCatalog(SDL2pp::Renderer& renderer);

    std::optional<Sprite> sprite(const ItemInfo& item);
};

#endif  // CLIENT_GAME_ITEM_CATALOG_H_
