#include "model/sub_zone.h"

#include <algorithm>

#include "catalog/asset_library.h"
#include "core/grid.h"

namespace {
const TileRef EMPTY_TILE{};
}  // namespace

SubZone::SubZone(int id, QSize size): m_id(id), m_size(size), m_nextPlacementId(1) {
    for (QVector<QVector<Cell>>& layer: m_layers) {
        layer = QVector<QVector<Cell>>(m_size.height(), QVector<Cell>(m_size.width()));
    }
}

int SubZone::id() const { return m_id; }

QSize SubZone::size() const { return m_size; }

bool SubZone::contains(QPoint tile) const { return Grid::contains(m_size, tile); }

void SubZone::resize(QSize size) {
    // A prefab can only exist whole: if part of it is left outside, it is erased
    const QRect kept(QPoint(0, 0), size);
    for (const PrefabPlacement& placement: m_placements) {
        if (kept.contains(placement.area)) {
            continue;
        }
        for (int y = placement.area.top(); y <= placement.area.bottom(); ++y) {
            for (int x = placement.area.left(); x <= placement.area.right(); ++x) {
                cellAt(placement.layer, QPoint(x, y)) = Cell{};
            }
        }
    }
    m_placements.removeIf(
            [&kept](const PrefabPlacement& placement) { return !kept.contains(placement.area); });

    for (QVector<QVector<Cell>>& layer: m_layers) {
        layer.resize(size.height());
        for (QVector<Cell>& row: layer) {
            row.resize(size.width());
        }
    }
    m_size = size;
}

const TileRef& SubZone::tileAt(int layer, QPoint tile) const {
    return isInside(layer, tile) ? cellAt(layer, tile).tile : EMPTY_TILE;
}

int SubZone::placementAt(int layer, QPoint tile) const {
    return isInside(layer, tile) ? cellAt(layer, tile).placementId : 0;
}

bool SubZone::isSolid(QPoint tile, const AssetLibrary& assets) const {
    for (int layer = 0; layer < EditorConfig::LAYER_COUNT; ++layer) {
        if (assets.isSolid(tileAt(layer, tile))) {
            return true;
        }
    }
    return false;
}

bool SubZone::isOccupied(int layer, QPoint tile) const {
    if (!isInside(layer, tile)) {
        return false;
    }
    const Cell& cell = cellAt(layer, tile);
    return !cell.tile.isEmpty() || cell.placementId != 0;
}

bool SubZone::canPaintTile(int layer, QPoint tile) const {
    return isInside(layer, tile) && cellAt(layer, tile).placementId == 0;
}

bool SubZone::paintTile(int layer, QPoint tile, const TileRef& ref) {
    if (!canPaintTile(layer, tile) || ref.isEmpty()) {
        return false;
    }
    cellAt(layer, tile).tile = ref;
    return true;
}

bool SubZone::canPlacePrefab(int layer, const QRect& area) const {
    if (!isValidLayer(layer) || !Grid::contains(m_size, area)) {
        return false;
    }
    for (int y = area.top(); y <= area.bottom(); ++y) {
        for (int x = area.left(); x <= area.right(); ++x) {
            if (isOccupied(layer, QPoint(x, y))) {
                return false;
            }
        }
    }
    return true;
}

bool SubZone::placePrefab(int layer, QPoint origin, const QString& tilesetId,
                          const PrefabDefinition& prefab) {
    const QRect area(origin, QSize(prefab.widthTiles, prefab.heightTiles));
    if (prefab.id.isEmpty() || !canPlacePrefab(layer, area)) {
        return false;
    }

    // Each cell gets the matching tile of the prefab inside its spritesheet
    for (int dy = 0; dy < area.height(); ++dy) {
        for (int dx = 0; dx < area.width(); ++dx) {
            cellAt(layer, origin + QPoint(dx, dy)).tile =
                    TileRef{tilesetId, prefab.sourceX + dx, prefab.sourceY + dy};
        }
    }
    addPlacement(layer, area, tilesetId, prefab.id);
    return true;
}

QVector<QPoint> SubZone::erase(int layer, QPoint tile) {
    QVector<QPoint> changedCells;
    if (!isInside(layer, tile)) {
        return changedCells;
    }

    // Erasing any cell of a prefab erases the whole prefab
    const int placementId = cellAt(layer, tile).placementId;
    if (placementId != 0) {
        const auto placement = std::find_if(
                m_placements.begin(), m_placements.end(),
                [placementId](const PrefabPlacement& p) { return p.id == placementId; });
        if (placement != m_placements.end()) {
            const QRect area = placement->area;
            for (int y = area.top(); y <= area.bottom(); ++y) {
                for (int x = area.left(); x <= area.right(); ++x) {
                    cellAt(layer, QPoint(x, y)) = Cell{};
                    changedCells.append(QPoint(x, y));
                }
            }
            m_placements.erase(placement);
            return changedCells;
        }
    }

    Cell& cell = cellAt(layer, tile);
    if (!cell.tile.isEmpty() || cell.placementId != 0) {
        cell = Cell{};
        changedCells.append(tile);
    }
    return changedCells;
}

bool SubZone::restorePrefabPlacement(int layer, const QRect& area, const QString& tilesetId,
                                     const QString& prefabId) {
    if (!isValidLayer(layer) || !Grid::contains(m_size, area) ||
        !isAreaFreeOfPrefabs(layer, area)) {
        return false;
    }
    addPlacement(layer, area, tilesetId, prefabId);
    return true;
}

const QVector<PrefabPlacement>& SubZone::prefabPlacements() const { return m_placements; }

bool SubZone::isValidLayer(int layer) { return layer >= 0 && layer < EditorConfig::LAYER_COUNT; }

bool SubZone::isInside(int layer, QPoint tile) const {
    return isValidLayer(layer) && Grid::contains(m_size, tile);
}

SubZone::Cell& SubZone::cellAt(int layer, QPoint tile) {
    return m_layers[layer][tile.y()][tile.x()];
}

const SubZone::Cell& SubZone::cellAt(int layer, QPoint tile) const {
    return m_layers[layer][tile.y()][tile.x()];
}

bool SubZone::isAreaFreeOfPrefabs(int layer, const QRect& area) const {
    for (int y = area.top(); y <= area.bottom(); ++y) {
        for (int x = area.left(); x <= area.right(); ++x) {
            if (cellAt(layer, QPoint(x, y)).placementId != 0) {
                return false;
            }
        }
    }
    return true;
}

int SubZone::addPlacement(int layer, const QRect& area, const QString& tilesetId,
                          const QString& prefabId) {
    const int placementId = m_nextPlacementId++;
    for (int y = area.top(); y <= area.bottom(); ++y) {
        for (int x = area.left(); x <= area.right(); ++x) {
            cellAt(layer, QPoint(x, y)).placementId = placementId;
        }
    }
    m_placements.append({placementId, tilesetId, prefabId, layer, area});
    return placementId;
}
