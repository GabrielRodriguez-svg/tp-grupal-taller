#ifndef MAP_SCENE_H
#define MAP_SCENE_H

#include <QColor>
#include <QGraphicsPixmapItem>
#include <QGraphicsRectItem>
#include <QGraphicsScene>
#include <QGraphicsSceneMouseEvent>
#include <QHash>
#include <QJsonObject>
#include <QPainter>
#include <QPixmap>
#include <QPoint>
#include <QRect>
#include <QRectF>
#include <QSize>

#include "catalog/asset_definitions.h"
#include "core/editor_config.h"

class AreaSelectionTool;
class QKeyEvent;

struct TileData {
    QGraphicsPixmapItem* visualItem = nullptr;
    // -1 indicates no tile present
    int srcX = -1;
    int srcY = -1;
    QString tilesetId;
    int prefabPlacementId = 0;  // Used for identifying tiles that are part of a prefab placement
    QString prefabId;
    int prefabOriginX = -1;
    int prefabOriginY = -1;
};

class MapScene: public QGraphicsScene {
    Q_OBJECT

public:
    explicit MapScene(QObject* parent = nullptr);
    QJsonObject generateSubZoneJson(int subZoneId) const;
    bool loadSubZoneJson(const QJsonObject& subZoneObject, int width, int height,
                         const QHash<QString, QPixmap>& tileImages,
                         const QHash<QString, PrefabDefinition>& prefabs, int& unresolvedTileCount,
                         QString& errorMessage);
    void updatePlacementPreview(const QPointF scenePos);
    int currentLayer() const;

    void beginAreaSelection(const QString& label, const QColor& color,
                            const QSize& requiredSize = QSize());
    void cancelAreaSelection();

public slots:
    void setCurrentBrush(const QPixmap& brush, const int srcX, const int srcY,
                         const QString& tilesetId);
    void setCurrentPrefabBrush(const QPixmap& image, int sourceX, int sourceY, int widthTiles,
                               int heightTiles, const QString& tilesetId, const QString& prefabId,
                               const QString& prefabName);
    void setCurrentLayer(int layer);
    void clearPlacementPreview();

protected:
    void drawForeground(QPainter* painter, const QRectF& rect) override;
    void drawBackground(QPainter* painter, const QRectF& rect) override;

    void mousePressEvent(QGraphicsSceneMouseEvent* event) override;
    void mouseMoveEvent(QGraphicsSceneMouseEvent* event) override;
    void mouseReleaseEvent(QGraphicsSceneMouseEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;

signals:
    void tileRightClicked(const QPoint& tilePosition);
    void currentLayerChanged(int layer);

    void areaSelected(const QRect& area);
    void areaSelectionCancelled();

private:
    enum class BrushMode { None, Tile, Prefab };

    int m_currentLayer;
    QRectF mapBounds() const;

    // Current brush variables
    BrushMode m_brushMode;
    QPixmap m_currentBrushImage;
    QString m_currentTilesetId;

    // Used only by tile brushes.
    QPoint m_currentTileSource;

    // Used only by prefab brushes.
    PrefabDefinition m_currentPrefab;
    int m_nextPrefabPlacementId;

    QGraphicsPixmapItem* m_placementPreview;
    QGraphicsRectItem* m_placementPreviewOutline;

    QPointF m_lastMousePosition;
    bool m_hasMousePosition;
    AreaSelectionTool* m_areaSelectionTool;

    // Drawn tiles matrix
    TileData m_tiles[EditorConfig::LAYER_COUNT][EditorConfig::MAP_WIDTH][EditorConfig::MAP_HEIGHT];

    bool checkGridBounds(const int& gridX, const int& gridY);

    void replaceTileIfExists(int gridX, int gridY);
    void removePrefabPlacement(int placementId);

    void paintTile(QPointF scenePos);
    void placePrefab(QPointF scenePos);
    void eraseTile(QPointF scenePos);
    void prefabPlacementOrigin(QPointF scenePos, int& originX, int& originY) const;
    bool isTileOccupied(int gridX, int gridY) const;
    bool canPlacePrefab(int originX, int originY) const;
    QPoint gridPosition(const QPointF& scenePos, bool clampToMap) const;
};

#endif  // MAP_SCENE_H
