#ifndef PALETTESCENE_H
#define PALETTESCENE_H

#include <QGraphicsRectItem>
#include <QGraphicsScene>
#include <QGraphicsSceneMouseEvent>
#include <QPixmap>

class PaletteScene: public QGraphicsScene {
    Q_OBJECT
public:
    explicit PaletteScene(QObject* parent = nullptr);
    void setSpritesheet(const QPixmap& pixmap);
signals:
    void tileSelected(QPixmap tileImage, int srcX, int srcY, QString spriteSheetName);

protected:
    void mousePressEvent(QGraphicsSceneMouseEvent* event) override;

private:
    int tileSize;
    int selectedTileX;
    int selectedTileY;

    QGraphicsRectItem* selectionBox;
    QPixmap m_spritesheet;
};

#endif  // PALETTESCENE_H
