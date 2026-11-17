#ifndef CLIENT_SAVED_GAMES_H_
#define CLIENT_SAVED_GAMES_H_

#include <QString>
#include <optional>
#include <string>
#include <vector>

#include "common/constants.h"
#include "lobby/model/appearance.h"

struct SavedGame {
    GameID game_id;
    std::string character_name;
    Appearance appearance;
};

class QJsonObject;

class SavedGames {
private:
    QString path;

    static QString default_path();
    static QJsonObject to_json(const SavedGame& game);
    static SavedGame from_json(const QJsonObject& object);

    bool save(const std::vector<SavedGame>& games) const;

public:
    SavedGames();
    explicit SavedGames(const QString& file_path);

    std::vector<SavedGame> load() const;
    std::optional<SavedGame> find(GameID game_id) const;

    bool add(const SavedGame& game);
    bool remove(GameID game_id);
};

#endif  // CLIENT_SAVED_GAMES_H_
