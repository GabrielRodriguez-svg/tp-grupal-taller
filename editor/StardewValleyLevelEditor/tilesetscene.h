#ifndef TILESETSCENE_H
#define TILESETSCENE_H

#include <QGraphicsRectItem>
#include <QGraphicsScene>
#include <QGraphicsSceneMouseEvent>
#include <QList>
#include <QPair>
#include <QPixmap>
#include <QString>

#include "assetdefinitions.h"
#include "globals.h"

class TilesetScene: public QGraphicsScene {
    Q_OBJECT
public:
    explicit TilesetScene(QObject* parent = nullptr);
    void setSpritesheetRows(const QList<QList<SpritesheetViewData>>& spritesheetRows);
signals:
    void tileSelected(QPixmap tileImage, int srcX, int srcY, QString spriteSheetName);
    void prefabSelected(QPixmap image, int sourceX, int sourceY, int widthTiles, int heightTiles,
                        QString logicalSheetId, QString spriteSheetName, QString prefabName,
                        QStringList logicalTileIds);

protected:
    void mousePressEvent(QGraphicsSceneMouseEvent* event) override;

private:
    struct Spritesheet {
        SpritesheetViewData data;
        QRectF bounds;
    };

    QList<Spritesheet> m_spritesheets;
    int selectedTileX;
    int selectedTileY;
    QGraphicsRectItem* selectionBox;
    void addSelectionBox();
    void selectTile(int spritesheetIndex, int tileX, int tileY);
    void selectPrefab(int spritesheetIndex, const PrefabDefinition& prefab);
};

#endif  // TILESETSCENE_H
