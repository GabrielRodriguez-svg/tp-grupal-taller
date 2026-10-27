#ifndef MAPSCENE_H
#define MAPSCENE_H

#include <QGraphicsPixmapItem>
#include <QGraphicsScene>
#include <QGraphicsSceneMouseEvent>
#include <QPainter>
#include <QPixmap>

class MapScene: public QGraphicsScene {
public:
    explicit MapScene(QObject* parent = nullptr);
public slots:
    void setCurrentBrush(QPixmap brush);
    void setCurrentLayer(int layer);

protected:
    void drawForeground(QPainter* painter, const QRectF& rect) override;
    void drawBackground(QPainter* painter, const QRectF& rect) override;

    void mousePressEvent(QGraphicsSceneMouseEvent* event) override;
    void mouseMoveEvent(QGraphicsSceneMouseEvent* event) override;

private:
    int tileSize;
    QPixmap currentBrush;
    int currentLayer;

    // Drawn tiles matrix
    QGraphicsPixmapItem* m_tiles[3][50][50];

    bool checkGridBounds(int& gridX, int& gridY);

    void replaceTileIfExists(int gridX, int gridY);

    void paintTile(QPointF scenePos);
    void eraseTile(QPointF scenePos);
};

#endif  // MAPSCENE_H
