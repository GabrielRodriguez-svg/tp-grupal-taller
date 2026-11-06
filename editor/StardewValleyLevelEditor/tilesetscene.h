#ifndef TILESETSCENE_H
#define TILESETSCENE_H

#include <QGraphicsRectItem>
#include <QGraphicsScene>
#include <QGraphicsSceneMouseEvent>
#include <QList>
#include <QPair>
#include <QPixmap>
#include <QString>

#include "globals.h"

class TilesetScene: public QGraphicsScene {
    Q_OBJECT
public:
    explicit TilesetScene(QObject* parent = nullptr);
    void setSpritesheetRows(const QList<QList<QPair<QString, QPixmap>>>& spritesheetRows);
signals:
    void tileSelected(QPixmap tileImage, int srcX, int srcY, QString spriteSheetName);

protected:
    void mousePressEvent(QGraphicsSceneMouseEvent* event) override;

private:
    struct Spritesheet {
        QPixmap image;
        QString name;
        QRectF bounds;
    };

    QList<Spritesheet> m_spritesheets;
    int selectedTileX;
    int selectedTileY;
    QGraphicsRectItem* selectionBox;
    void addSelectionBox();
    void selectTile(int spritesheetIndex, int tileX, int tileY);
};

#endif  // TILESETSCENE_H
