#ifndef TRIGGER_MANAGER_H
#define TRIGGER_MANAGER_H

#include <QHash>
#include <QObject>
#include <QPoint>
#include <QString>
#include <QVector>
#include <functional>
#include <optional>

#include "core/zone_type.h"
#include "model/map_location.h"

class MapDocument;
class MapScene;
class QColor;
class QGraphicsRectItem;

// Places and erases the triggers of the map (they are kept in MapDocument) and draws their
// markers from it
// Placing one takes two clicks in the trigger layer: the source tile and then the destination tile
class TriggerManager: public QObject {
    Q_OBJECT

public:
    // Finds the scene that draws a subzone (nullptr if there is none)
    using SceneLookup = std::function<MapScene*(ZoneType zone, int subZoneId)>;

    TriggerManager(MapDocument& document, SceneLookup sceneFor, QObject* parent = nullptr);

    // Listens to the clicks and layer changes of a scene. Called once for every new scene
    void registerScene(MapScene* scene);
    // Forgets the markers of a scene (about to be deleted)
    void unregisterScene(MapScene* scene);
    bool isPlacementActive() const;
    void startPlacement(ZoneType sourceZone, int sourceSubZoneId, ZoneType targetZone,
                        int targetSubZoneId);
    // Redraws the markers of every subzone from the document (for example after loading a map)
    void rebuildAllMarkers();

public slots:
    void cancelPlacement();

signals:
    void layerChangeRequested(int layer);
    void subZoneChangeRequested(ZoneType zone, int subZoneId);
    void errorOccurred(const QString& message);

private:
    enum class PlacementStage { None, Source, Destination };

    MapDocument& m_document;
    SceneLookup m_sceneFor;

    PlacementStage m_placementStage;
    MapLocation m_source;  // Its tile is set by the first click
    MapLocation m_target;  // Its tile is set by the second click
    // Source already chosen and it's waiting for a destination (owned by the source scene)
    QGraphicsRectItem* m_waitingSourceMarker;

    // Markers drawn in each scene (owned by the scene)
    QHash<MapScene*, QVector<QGraphicsRectItem*>> m_markers;

    void handleTileClicked(MapScene* scene, QPoint tile, Qt::MouseButton button);
    void finishPlacement(QPoint destinationTile);
    void removeTriggerAt(MapScene* scene, QPoint tile);
    void clearPlacementState();
    // Location of `tile` in the subzone the scene draws (nullopt if the scene is not found)
    std::optional<MapLocation> locationOf(MapScene* scene, QPoint tile) const;

    void rebuildMarkers(ZoneType zone, int subZoneId);
    void setMarkersVisible(MapScene* scene, bool visible);
    static QGraphicsRectItem* createMarker(MapScene* scene, QPoint tile, const QColor& color,
                                           const QString& label);
};

#endif  // TRIGGER_MANAGER_H
