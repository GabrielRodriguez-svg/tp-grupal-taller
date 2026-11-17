#include "lobby/model/saved_games.h"

#include <QColor>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <QStandardPaths>
#include <algorithm>
#include <cstdint>

namespace {
constexpr const char* FILE_NAME = "saved_games.json";
}  // namespace

QString SavedGames::default_path() {
    return QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/" + FILE_NAME;
}

QJsonObject SavedGames::to_json(const SavedGame& game) {
    const Appearance& a = game.appearance;
    return QJsonObject{{"game_id", static_cast<int>(game.game_id)},
                       {"character_name", QString::fromStdString(game.character_name)},
                       {"hair", static_cast<int>(a.hair)},
                       {"accessory", static_cast<int>(a.accessory)},
                       {"hat", static_cast<int>(a.hat)},
                       {"pants", static_cast<int>(a.pants)},
                       {"shirt", static_cast<int>(a.shirt)},
                       {"hair_color", a.hair_color.name()},
                       {"pants_color", a.pants_color.name()}};
}

SavedGame SavedGames::from_json(const QJsonObject& object) {
    return SavedGame{static_cast<GameID>(object["game_id"].toInt()),
                     object["character_name"].toString().toStdString(),
                     Appearance{static_cast<uint8_t>(object["hair"].toInt()),
                                static_cast<uint8_t>(object["accessory"].toInt()),
                                static_cast<uint8_t>(object["hat"].toInt()),
                                static_cast<uint8_t>(object["pants"].toInt()),
                                static_cast<uint8_t>(object["shirt"].toInt()),
                                QColor(object["hair_color"].toString()),
                                QColor(object["pants_color"].toString())}};
}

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
        const SavedGame game = from_json(entry.toObject());
        if (game.character_name.empty() || game.appearance.pants == 0 ||
            game.appearance.shirt == 0) {
            continue;
        }
        games.push_back(game);
    }
    return games;
}

std::optional<SavedGame> SavedGames::find(GameID game_id) const {
    const std::vector<SavedGame> games = load();
    const auto it = std::find_if(games.begin(), games.end(), [game_id](const SavedGame& game) {
        return game.game_id == game_id;
    });
    if (it == games.end()) {
        return std::nullopt;
    }
    return *it;
}

bool SavedGames::save(const std::vector<SavedGame>& games) const {
    QJsonArray entries;
    for (const SavedGame& game: games) {
        entries.append(to_json(game));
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
