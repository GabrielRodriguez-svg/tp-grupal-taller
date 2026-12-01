#ifndef SERVER_GAME_PERSISTENCE_SAVE_STORE_H
#define SERVER_GAME_PERSISTENCE_SAVE_STORE_H

#include <cstdint>
#include <filesystem>
#include <map>

#include "server/game/persistence/saved_game.h"


class SaveStore {
private:
    std::filesystem::path directory;

public:
    explicit SaveStore(std::filesystem::path directory);

    // escribe la partida entera, reescribe la anterior
    void save(uint32_t game_id, const SavedGame& game) const;

    // lee todas las partidas de la carpeta
    std::map<uint32_t, SavedGame> load_all() const;
};

#endif
