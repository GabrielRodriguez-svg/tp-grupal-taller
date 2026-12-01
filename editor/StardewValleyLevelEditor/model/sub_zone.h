#ifndef SUB_ZONE_H
#define SUB_ZONE_H

#include <QPoint>
#include <QRect>
#include <QSize>
#include <QString>
#include <QVector>
#include <array>

#include "catalog/asset_definitions.h"
#include "core/editor_config.h"
#include "core/tile_ref.h"
#include "model/prefab_placement.h"

class AssetLibrary;

// Data of one subzone: a grid of tiles per layer plus the prefabs placed on it
// It holds the editing rules (painted, placed & erased) and knows nothing about how it is drawn
// Positions are in tiles; layers go from 0 to EditorConfig::LAYER_COUNT - 1
class SubZone {
public:
    SubZone(int id, QSize size);

    int id() const;
    QSize size() const;
    bool contains(QPoint tile) const;

    // Changes the size keeping the top left corner: new cells are empty, the cells outside the new
    // size are dropped and so is every prefab that doesn't fit whole anymore
    void resize(QSize size);

    // Tile at the given cell (TileRef empty reference if: cell is empty or outside the subzone)
    const TileRef& tileAt(int layer, QPoint tile) const;
    // Id of the prefab placement covering the cell (0 if none)
    int placementAt(int layer, QPoint tile) const;
    // True if the cell has a tile or belongs to a prefab
    bool isOccupied(int layer, QPoint tile) const;
    // True if the tile of any layer of the cell blocks movement
    bool isSolid(QPoint tile, const AssetLibrary& assets) const;

    // A single tile can be painted on any cell that is not part of a prefab
    bool canPaintTile(int layer, QPoint tile) const;
    // Paints (or replaces) the tile of one cell (Returns false if it is not allowed, otherwise
    // return true if painted successfully)
    bool paintTile(int layer, QPoint tile, const TileRef& ref);

    // A prefab needs its whole area to be inside the subzone and free of tiles and other prefabs
    bool canPlacePrefab(int layer, const QRect& area) const;
    // Places the prefab with its top left corner at `origin` (Returns false if it is not allowed
    // and true if it was placed successfully)
    bool placePrefab(int layer, QPoint origin, const QString& tilesetId,
                     const PrefabDefinition& prefab);

    // Erases the cell. If it belongs to a prefab, the whole prefab is erased
    // Returns every cell that changed (empty if nothing was there)
    QVector<QPoint> erase(int layer, QPoint tile);

    // Marks an area whose tiles are already set as a prefab placement. Used in map loading
    // Returns false if the area is outside the subzone or overlaps another prefab
    bool restorePrefabPlacement(int layer, const QRect& area, const QString& tilesetId,
                                const QString& prefabId);

    const QVector<PrefabPlacement>& prefabPlacements() const;

private:
    friend class Zone;  // Friend class so Zone can modify the subzone id (when deleting other
                        // subzones)

    struct Cell {
        TileRef tile;
        int placementId = 0;
    };

    int m_id;
    QSize m_size;
    std::array<QVector<QVector<Cell>>, EditorConfig::LAYER_COUNT> m_layers;  // [layer][y][x]
    QVector<PrefabPlacement> m_placements;
    int m_nextPlacementId;

    static bool isValidLayer(int layer);
    bool isInside(int layer, QPoint tile) const;
    Cell& cellAt(int layer, QPoint tile);
    const Cell& cellAt(int layer, QPoint tile) const;
    bool isAreaFreeOfPrefabs(int layer, const QRect& area) const;
    int addPlacement(int layer, const QRect& area, const QString& tilesetId,
                     const QString& prefabId);
};

#endif  // SUB_ZONE_H
