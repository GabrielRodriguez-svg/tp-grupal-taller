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
#include <QVector>
#include <array>
#include <memory>

#include "catalog/asset_definitions.h"
#include "core/editor_config.h"

class AreaSelectionTool;
class QKeyEvent;
class SubZone;

// Draws ONE subzone and manages the user's mouse input, transforming them to subzone edit (The tile
// data and the editing rules live in SubZone) This class only keeps the graphic items (SubZone
// outlives the scene)
class MapScene: public QGraphicsScene {
    Q_OBJECT

public:
    explicit MapScene(QObject* parent = nullptr);
    

    const SubZone& subZone() const;

    QJsonObject generateSubZoneJson() const;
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

    QGraphicsPixmapItem* m_placementPreview;
    QGraphicsRectItem* m_placementPreviewOutline;

    QPointF m_lastMousePosition;
    bool m_hasMousePosition;
    AreaSelectionTool* m_areaSelectionTool;

    std::unique_ptr<SubZone> m_subZone;

    // Graphic item drawn for each cell of each layer (nullptr where nothing is drawn)
    // Indexed: [layer][y][x] like the cells in subzone
    std::array<QVector<QVector<QGraphicsPixmapItem*>>, EditorConfig::LAYER_COUNT> m_tileItems;

    void paintTile(QPointF scenePos);
    void placePrefab(QPointF scenePos);
    void eraseTile(QPointF scenePos);
    QPoint prefabPlacementOrigin(QPointF scenePos) const;

    void resetTileItems();
    QGraphicsPixmapItem*& tileItemAt(int layer, QPoint tile);
    void setTileItem(int layer, QPoint tile, const QPixmap& image);
    void clearTileItem(int layer, QPoint tile);
};

#endif  // MAP_SCENE_H
