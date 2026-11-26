#ifndef CLIENT_GAME_ITEM_CATALOG_H_
#define CLIENT_GAME_ITEM_CATALOG_H_

#include <cstdint>
#include <unordered_map>

#include <SDL2pp/SDL2pp.hh>

#include "common/protocol/game/server_to_client/server_msg.h"

/*
    Sprites de los items del juego. Traduce (item_type, subtype) del protocolo a la textura que
    se dibuja, para que Inventory y Hud no conozcan los archivos ni los enums de cada item.
*/
class ItemCatalog {
private:
    std::unordered_map<uint16_t, SDL2pp::Texture> textures;

public:
    explicit ItemCatalog(SDL2pp::Renderer& renderer);

    static constexpr uint16_t key(uint8_t item_type, uint8_t subtype) {
        return static_cast<uint16_t>((item_type << 8) | subtype);
    }

    SDL2pp::Texture* texture(const ItemInfo& item);
};

#endif  // CLIENT_GAME_ITEM_CATALOG_H_
