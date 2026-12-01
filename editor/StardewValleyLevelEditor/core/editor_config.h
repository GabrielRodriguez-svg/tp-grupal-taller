#ifndef EDITOR_CONFIG_H
#define EDITOR_CONFIG_H

#include <QSize>
#include <QString>

namespace EditorConfig {
constexpr int TILE_SIZE = 16;
// Every subzone has its own size (in tiles), each side between these limits
constexpr int MIN_SUBZONE_SIDE = 1;
constexpr int MAX_SUBZONE_SIDE = 100;
constexpr QSize DEFAULT_SUBZONE_SIZE{50, 50};

// TEMP POSITION (Later on a MapValidator maybe?)
constexpr bool isValidSubZoneSize(QSize size) {
    return size.width() >= MIN_SUBZONE_SIDE && size.width() <= MAX_SUBZONE_SIDE &&
           size.height() >= MIN_SUBZONE_SIDE && size.height() <= MAX_SUBZONE_SIDE;
}
constexpr int LAYER_COUNT = 4;
constexpr int TRIGGER_LAYER = LAYER_COUNT;
constexpr int MARGIN_SIZE = 10;

constexpr double UI_ZOOM = 3.0;

inline const QString TILESETS_MANIFEST_PATH = QStringLiteral("common/tilesets.json");

}  // namespace EditorConfig

#endif  // EDITOR_CONFIG_H
