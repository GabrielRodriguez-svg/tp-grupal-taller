#include "lobby/model/saved_games.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <QStandardPaths>
#include <algorithm>

namespace {
constexpr const char* FILE_NAME = "saved_games.json";
constexpr const char* GAME_ID_KEY = "game_id";
constexpr const char* PLAYER_ID_KEY = "player_id";

QString default_path() {
    return QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/" + FILE_NAME;
}
}  // namespace

SavedGames::SavedGames(): path(default_path()) {}

SavedGames::SavedGames(const QString& file_path): path(file_path) {}

std::vector<SavedGame> SavedGames::load() const {
    std::vector<SavedGame> games;

    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        return games;
    }

    const QJsonDocument document = QJsonDocument::fromJson(file.readAll());
    if (!document.isArray()) {
        return games;
    }

    const QJsonArray entries = document.array();
    for (const QJsonValue& entry: entries) {
        const QJsonObject object = entry.toObject();
        if (!object.contains(GAME_ID_KEY)) {
            continue;
        }
        games.push_back({static_cast<GameID>(object[GAME_ID_KEY].toDouble()),
                         static_cast<uint8_t>(object[PLAYER_ID_KEY].toInt())});
    }
    return games;
}

bool SavedGames::save(const std::vector<SavedGame>& games) const {
    QJsonArray entries;
    for (const SavedGame& game: games) {
        QJsonObject object;
        object[GAME_ID_KEY] = static_cast<double>(game.game_id);
        object[PLAYER_ID_KEY] = static_cast<int>(game.player_id);
        entries.append(object);
    }

    QDir().mkpath(QFileInfo(path).absolutePath());

    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly)) {
        return false;
    }
    file.write(QJsonDocument(entries).toJson());
    return file.commit();
}

bool SavedGames::add(const SavedGame& game) {
    std::vector<SavedGame> games = load();

    const auto existing = std::find_if(games.begin(), games.end(), [&game](const SavedGame& other) {
        return other.game_id == game.game_id;
    });
    if (existing != games.end()) {
        *existing = game;
    } else {
        games.push_back(game);
    }
    return save(games);
}

bool SavedGames::remove(GameID game_id) {
    std::vector<SavedGame> games = load();
    games.erase(
            std::remove_if(games.begin(), games.end(),
                           [game_id](const SavedGame& game) { return game.game_id == game_id; }),
            games.end());
    return save(games);
}
