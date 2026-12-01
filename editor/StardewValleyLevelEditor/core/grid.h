#ifndef GRID_H
#define GRID_H

#include <QPoint>
#include <QPointF>
#include <QRect>
#include <QRectF>
#include <QSize>
#include <cmath>

#include "core/editor_config.h"

// Conversions between scene coordinates (pixels) and map coordinates (tiles), plus bounds
// checks against a map of a given size (in tiles)
namespace Grid {

// Tile that contains the given scene position
inline QPoint sceneToTile(const QPointF& scenePos) {
    return QPoint(static_cast<int>(std::floor(scenePos.x() / EditorConfig::TILE_SIZE)),
                  static_cast<int>(std::floor(scenePos.y() / EditorConfig::TILE_SIZE)));
}

// Scene position of the top-left corner of the given tile
inline QPointF tileToScene(const QPoint& tile) {
    return QPointF(tile.x() * EditorConfig::TILE_SIZE, tile.y() * EditorConfig::TILE_SIZE);
}

// Scene rectangle covered by an area measured in tiles
inline QRectF tileAreaToScene(const QRect& tiles) {
    return QRectF(tiles.x() * EditorConfig::TILE_SIZE, tiles.y() * EditorConfig::TILE_SIZE,
                  tiles.width() * EditorConfig::TILE_SIZE,
                  tiles.height() * EditorConfig::TILE_SIZE);
}

// Pixel rectangle of an area measured in tiles (Default height/width tiles is 1). Used to cut tiles
// out of a spritesheet
inline QRect tileAreaToPixels(int x, int y, int widthTiles = 1, int heightTiles = 1) {
    return QRect(x * EditorConfig::TILE_SIZE, y * EditorConfig::TILE_SIZE,
                 widthTiles * EditorConfig::TILE_SIZE, heightTiles * EditorConfig::TILE_SIZE);
}

// True if the tile is inside the map
inline bool contains(const QSize& mapSize, const QPoint& tile) {
    return tile.x() >= 0 && tile.y() >= 0 && tile.x() < mapSize.width() &&
           tile.y() < mapSize.height();
}

// True if the whole area is inside the map (and the area is not empty)
inline bool contains(const QSize& mapSize, const QRect& area) {
    return !area.isEmpty() && area.x() >= 0 && area.y() >= 0 &&
           area.x() + area.width() <= mapSize.width() &&
           area.y() + area.height() <= mapSize.height();
}

inline QPoint clamp(const QSize& mapSize, const QPoint& tile) {
    return QPoint(qBound(0, tile.x(), mapSize.width() - 1),
                  qBound(0, tile.y(), mapSize.height() - 1));
}

}  // namespace Grid

#endif  // GRID_H
