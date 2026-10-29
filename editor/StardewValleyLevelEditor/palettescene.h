#ifndef PALETTESCENE_H
#define PALETTESCENE_H

#include <QGraphicsRectItem>
#include <QGraphicsScene>
#include <QGraphicsSceneMouseEvent>
#include <QPixmap>

#include "globals.h"

class PaletteScene: public QGraphicsScene {
    Q_OBJECT
public:
    explicit PaletteScene(QObject* parent = nullptr);
    void setSpritesheet(const QPixmap& pixmap, const QString& spriteSheetName);
signals:
    void tileSelected(QPixmap tileImage, int srcX, int srcY, QString spriteSheetName);

protected:
    void mousePressEvent(QGraphicsSceneMouseEvent* event) override;

private:
    int selectedTileX;
    int selectedTileY;
    QPixmap m_spritesheet;
    QString m_currentSpriteSheetName;

    QGraphicsRectItem* selectionBox;
    void addSelectionBox();
};

#endif  // PALETTESCENE_H
