#ifndef MAPSCENE_H
#define MAPSCENE_H

#include <QGraphicsPixmapItem>
#include <QGraphicsScene>
#include <QGraphicsSceneMouseEvent>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QPainter>
#include <QPixmap>
#include <QRectF>

#include "globals.h"

struct TileData {
    QGraphicsPixmapItem* visualItem = nullptr;
    // -1 indicates no tile present
    int srcX = -1;
    int srcY = -1;
    QString spriteSheetName = "";
};

class MapScene: public QGraphicsScene {
public:
    explicit MapScene(QObject* parent = nullptr);
    QJsonDocument generateMapJson() const;
public slots:
    void setCurrentBrush(const QPixmap& brush, const int srcX, const int srcY,
                         const QString& spriteSheetName);
    void setCurrentLayer(int layer);

protected:
    void drawForeground(QPainter* painter, const QRectF& rect) override;
    void drawBackground(QPainter* painter, const QRectF& rect) override;

    void mousePressEvent(QGraphicsSceneMouseEvent* event) override;
    void mouseMoveEvent(QGraphicsSceneMouseEvent* event) override;

private:
    int currentLayer;
    QRectF mapBounds() const;

    // Current brush variables
    QPixmap currentBrush;
    int currentBrushSrcX;
    int currentBrushSrcY;
    QString currentBrushSpriteSheetName;

    // Drawn tiles matrix
    TileData m_tiles[EditorConfig::LAYER_COUNT][EditorConfig::MAP_WIDTH][EditorConfig::MAP_HEIGHT];

    bool checkGridBounds(const int& gridX, const int& gridY);

    void replaceTileIfExists(int gridX, int gridY);

    void paintTile(QPointF scenePos);
    void eraseTile(QPointF scenePos);
};

#endif  // MAPSCENE_H
