#ifndef TRIGGER_MANAGER_H
#define TRIGGER_MANAGER_H

#include <QJsonArray>
#include <QObject>
#include <QPoint>
#include <QRect>
#include <QString>
#include <QVector>

#include "core/zone_type.h"

class QGraphicsRectItem;
class QGraphicsTextItem;
class MapScene;

struct TriggerEndpoint {
    MapScene* scene = nullptr;
    int zoneIndex = -1;
    ZoneType zoneType = ZoneType::Farm;
    int subZoneId = -1;
    QString label;
};

class TriggerManager: public QObject {
    Q_OBJECT

public:
    explicit TriggerManager(QObject* parent = nullptr);

    void registerScene(MapScene* scene);
    void unregisterScene(MapScene* scene);
    bool isPlacementActive() const;
    void startPlacement(const TriggerEndpoint& source, const TriggerEndpoint& target);
    void addLoadedConnection(const TriggerEndpoint& source, const TriggerEndpoint& target,
                             const QRect& sourceArea, const QRect& destinationArea);
    QJsonArray triggersForSubZone(ZoneType zoneType, int subZoneId) const;

public slots:
    void cancelPlacement();
    void removeTriggerPair(int triggerId);

signals:
    void layerChangeRequested(int layer);
    void subZoneChangeRequested(int zoneIndex, int subZoneId);
    void errorOccurred(const QString& message);

private:
    enum class PlacementStage { None, SourceArea, DestinationArea };

    struct TriggerOverlay {
        MapScene* scene = nullptr;
        QRect area;
        QGraphicsRectItem* outline = nullptr;
        QGraphicsRectItem* labelBackground = nullptr;
        QGraphicsTextItem* label = nullptr;
    };

    struct TriggerConnection {
        int id;
        TriggerEndpoint source;
        TriggerEndpoint target;
        QRect sourceArea;
        QRect destinationArea;
        TriggerOverlay sourceOverlay;
        TriggerOverlay destinationOverlay;
    };

    PlacementStage m_placementStage;
    int m_nextTriggerId;
    QVector<MapScene*> m_scenes;
    QVector<TriggerConnection> m_connections;
    TriggerEndpoint m_source;
    TriggerEndpoint m_target;
    QRect m_sourceArea;
    TriggerOverlay m_pendingSourceOverlay;

    void handleAreaSelected(MapScene* scene, const QRect& area);
    void handleTriggerTileRightClicked(MapScene* scene, const QPoint& tilePosition);
    void finishPlacement(const QRect& destinationArea);
    void clearPlacementState();
    bool canPlaceSourceArea(MapScene* scene, const QRect& area) const;
    TriggerOverlay createOverlay(MapScene* scene, const QRect& area, const QString& label,
                                 const QColor& color);
    void deleteOverlay(TriggerOverlay& overlay);
    void setOverlayVisible(TriggerOverlay& overlay, bool visible);
};

#endif  // TRIGGER_MANAGER_H
