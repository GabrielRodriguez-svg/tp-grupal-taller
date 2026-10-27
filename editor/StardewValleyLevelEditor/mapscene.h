#ifndef MAPSCENE_H
#define MAPSCENE_H

#include <QGraphicsScene>
#include <QPainter>

class MapScene: public QGraphicsScene {
public:
    explicit MapScene(QObject* parent = nullptr);

protected:
    void drawForeground(QPainter* painter, const QRectF& rect) override;
    void drawBackground(QPainter* painter, const QRectF& rect) override;

private:
    int tileSize;
};

#endif  // MAPSCENE_H
