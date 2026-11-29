#ifndef EDITOR_CONFIG_H
#define EDITOR_CONFIG_H

#include <QSize>
#include <QString>

namespace EditorConfig {
constexpr int TILE_SIZE = 16;
constexpr int MAP_WIDTH = 50;
constexpr int MAP_HEIGHT = 50;
constexpr QSize MAP_SIZE{MAP_WIDTH, MAP_HEIGHT};
constexpr int LAYER_COUNT = 4;
constexpr int TRIGGER_LAYER = LAYER_COUNT;
constexpr int MARGIN_SIZE = 10;

constexpr double UI_ZOOM = 3.0;

inline const QString TILESETS_MANIFEST_PATH = QStringLiteral("common/tilesets.json");

}  // namespace EditorConfig

#endif  // EDITOR_CONFIG_H
