#ifndef CLIENT_SAVED_GAMES_H_
#define CLIENT_SAVED_GAMES_H_

#include <QString>
#include <cstdint>
#include <vector>

struct SavedGame {
    uint32_t game_id;
    uint8_t player_id;
};

class SavedGames {
private:
    QString path;

    bool save(const std::vector<SavedGame>& games) const;

public:
    SavedGames();
    explicit SavedGames(const QString& file_path);

    std::vector<SavedGame> load() const;

    bool add(const SavedGame& game);
    bool remove(uint32_t game_id);
};

#endif  // CLIENT_SAVED_GAMES_H_
