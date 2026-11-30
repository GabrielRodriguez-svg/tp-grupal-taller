#ifndef TRIGGER_MANAGER_H
#define TRIGGER_MANAGER_H

#include <QObject>
#include <QPoint>
#include <QString>
#include <QVector>

#include "core/zone_type.h"

class MapDocument;
class MapScene;
class QColor;
class TriggerMarkerItem;

struct TriggerEndpoint {
    MapScene* scene = nullptr;
    int zoneIndex = -1;
    ZoneType zoneType = ZoneType::Farm;
    int subZoneId = -1;
    QString label;
};

// Places and erases the triggers of the map (they are kept in MapDocument, each in its source
// subzone) and shows their markers
// Placing one takes two clicks in the trigger layer: the source tile and then the destination tile
class TriggerManager: public QObject {
    Q_OBJECT

public:
    explicit TriggerManager(MapDocument& document, QObject* parent = nullptr);

    void registerScene(MapScene* scene);
    void unregisterScene(MapScene* scene);
    bool isPlacementActive() const;
    void startPlacement(const TriggerEndpoint& source, const TriggerEndpoint& target);
    void addLoadedConnection(const TriggerEndpoint& source, const TriggerEndpoint& target,
                             QPoint sourceTile, QPoint destinationTile);

public slots:
    void cancelPlacement();
    void removeTriggerPair(int triggerId);

signals:
    void layerChangeRequested(int layer);
    void subZoneChangeRequested(int zoneIndex, int subZoneId);
    void errorOccurred(const QString& message);

private:
    enum class PlacementStage { None, Source, Destination };

    struct TriggerConnection {
        int id;
        TriggerEndpoint source;
        TriggerEndpoint target;
        QPoint sourceTile;
        QPoint destinationTile;
        // Owned by the source scene (MapScene)
        TriggerMarkerItem* sourceMarker = nullptr;
        // Owned by the target scene (MapScene). nullptr if the target zone is not in the map
        TriggerMarkerItem* destinationMarker = nullptr;
    };

    MapDocument& m_document;
    PlacementStage m_placementStage;
    int m_nextTriggerId;
    QVector<MapScene*> m_scenes;
    QVector<TriggerConnection> m_connections;
    TriggerEndpoint m_source;
    TriggerEndpoint m_target;
    QPoint m_sourceTile;
    // Source already chosen and it's waiting for a destination
    TriggerMarkerItem* m_waitingSourceMarker;

    void handleTileClicked(MapScene* scene, QPoint tile, Qt::MouseButton button);
    void removeTriggerAt(MapScene* scene, QPoint tile);
    void finishPlacement(QPoint destinationTile);
    void clearPlacementState();
    bool isSourceTile(const TriggerEndpoint& endpoint, QPoint tile) const;
    void setMarkersVisible(MapScene* scene, bool visible);
    static TriggerMarkerItem* createMarker(MapScene* scene, QPoint tile, const QColor& color,
                                           const QString& label);
};

#endif  // TRIGGER_MANAGER_H
