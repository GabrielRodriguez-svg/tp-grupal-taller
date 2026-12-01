#ifndef TILE_REF_H
#define TILE_REF_H

#include <QString>
#include <QStringView>
#include <optional>

// Reference to a single tile inside a tileset spritesheet: the tileset id (following the same
// format that's in common/tilesets.json) plus the tile column (x) and row (y) inside that
// spritesheet In the map files it's written as "tilesetId:x,y", and an empty cell is written as
// "EMPTY"
struct TileRef {
    QString tilesetId;
    int x = -1;
    int y = -1;

    bool isEmpty() const;

    // Returns "tilesetId:x,y", or "EMPTY" for an empty reference
    QString toString() const;

    // Parses "tilesetId:x,y" or "EMPTY" (empty reference)
    // Returns nullopt if the text has any other format (bad parsing)
    static std::optional<TileRef> parse(QStringView text);

    bool operator==(const TileRef& other) const = default;
};

#endif  // TILE_REF_H
