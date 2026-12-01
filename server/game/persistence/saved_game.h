#ifndef __SAVED_GAME_H__
#define __SAVED_GAME_H__

#include <cstdint>
#include <string>
#include <vector>


struct SavedSlot {
    uint8_t index;
    uint8_t item_type;
    uint8_t subtype;
    uint8_t quality;
    uint8_t amount;

    bool operator==(const SavedSlot&) const = default;
};


struct SavedPlayer {
    std::string name;

    // apariencia
    uint8_t accessory = 0;
    uint8_t hat = 0;
    uint8_t hair = 0;
    uint8_t hair_r = 0, hair_g = 0, hair_b = 0;
    uint8_t shirt = 0;
    uint8_t pants = 0;
    uint8_t pants_r = 0, pants_g = 0, pants_b = 0;

    uint32_t coins = 0;

    uint16_t life = 0, max_life = 0;
    uint16_t energy = 0, max_energy = 0;

    // ubicacion
    uint8_t zone = 0;
    uint8_t subzone = 0;
    float x = 0, y = 0;

    std::vector<SavedSlot> slots;

    bool operator==(const SavedPlayer&) const = default;
};

// cuanto se dono de un tipo de objeto
struct SavedDonation {
    uint8_t subtype;
    uint16_t amount;

    bool operator==(const SavedDonation&) const = default;
};

// progreso del centro comunitario
struct SavedCenter {
    std::vector<uint8_t> completed_sets;
    std::vector<SavedDonation> crops;
    std::vector<SavedDonation> metals;
    std::vector<SavedDonation> animal_products;
    std::vector<uint8_t> skeleton_rooms;
    uint32_t donated_coins = 0;

    bool operator==(const SavedCenter&) const = default;
};

struct SavedGame {
    std::string name;
    std::string creator;
    uint32_t map_id = 0;
    uint16_t day = 1;
    std::string code;
    std::vector<SavedPlayer> players;
    bool money_set_reward_active = false;
    SavedCenter center;

    bool operator==(const SavedGame&) const = default;
};

// pasa la partida a JSON
std::string saved_game_to_json(const SavedGame& game);

// lee una partida de JSON
SavedGame saved_game_from_json(const std::string& text);

#endif
