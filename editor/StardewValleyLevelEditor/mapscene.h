#ifndef MAPSCENE_H
#define MAPSCENE_H

#include <QGraphicsPixmapItem>
#include <QGraphicsRectItem>
#include <QGraphicsScene>
#include <QGraphicsSceneMouseEvent>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QPainter>
#include <QPixmap>
#include <QPoint>
#include <QRectF>

#include "assetdefinitions.h"
#include "globals.h"

struct TileData {
    QGraphicsPixmapItem* visualItem = nullptr;
    // -1 indicates no tile present
    int srcX = -1;
    int srcY = -1;
    QString spriteSheetName = "";
    QString logicalId;
    int prefabPlacementId = 0;  // Used for identifying tiles that are part of a prefab placement
};

class MapScene: public QGraphicsScene {
public:
    explicit MapScene(QObject* parent = nullptr);
    QJsonObject generateSubZoneJson(int subZoneId) const;
    void updatePlacementPreview(const QPointF scenePos);
public slots:
    void setCurrentBrush(const QPixmap& brush, const int srcX, const int srcY,
                         const QString& spriteSheetName);
    void setCurrentPrefabBrush(const QPixmap& image, int sourceX, int sourceY, int widthTiles,
                               int heightTiles, const QString& logicalSheetId,
                               const QString& spriteSheetName, const QString& prefabName,
                               const QStringList& logicalTileIds);
    void setCurrentLayer(int layer);
    void clearPlacementPreview();

protected:
    void drawForeground(QPainter* painter, const QRectF& rect) override;
    void drawBackground(QPainter* painter, const QRectF& rect) override;

    void mousePressEvent(QGraphicsSceneMouseEvent* event) override;
    void mouseMoveEvent(QGraphicsSceneMouseEvent* event) override;

private:
    enum class BrushMode { None, Tile, Prefab };

    int m_currentLayer;
    QRectF mapBounds() const;

    // Current brush variables
    BrushMode m_brushMode;
    QPixmap m_currentBrushImage;
    QString m_currentBrushSpriteSheetName;

    // Used only by tile brushes.
    QPoint m_currentTileSource;

    // Used only by prefab brushes.
    PrefabDefinition m_currentPrefab;
    QString m_currentPrefabLogicalSheetId;
    int m_nextPrefabPlacementId;

    QGraphicsPixmapItem* m_placementPreview;
    QGraphicsRectItem* m_placementPreviewOutline;

    QPointF m_lastMousePosition;
    bool m_hasMousePosition;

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
};

#endif  // MAPSCENE_H
