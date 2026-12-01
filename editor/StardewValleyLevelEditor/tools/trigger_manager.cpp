#include "tools/trigger_manager.h"

#include <QBrush>
#include <QColor>
#include <QGraphicsRectItem>
#include <QPen>
#include <QRect>
#include <memory>
#include <utility>

#include "core/editor_config.h"
#include "core/grid.h"
#include "model/map_document.h"
#include "model/sub_zone.h"
#include "model/trigger.h"
#include "scene/map_scene.h"

namespace {
const QColor SOURCE_COLOR(220, 45, 45);
const QColor DESTINATION_COLOR(35, 175, 75);
constexpr int MARKER_FILL_ALPHA = 110;
constexpr int MARKER_OUTLINE_WIDTH = 2;

QString sourceLabel(const MapLocation& target) {
    return QString("Hacia: %1").arg(subZoneDisplayName(target.zone, target.subZoneId));
}

QString destinationLabel(const MapLocation& source) {
    return QString("Desde: %1").arg(subZoneDisplayName(source.zone, source.subZoneId));
}
}  // namespace

TriggerManager::TriggerManager(MapDocument& document, SceneLookup sceneFor, QObject* parent):
        QObject(parent),
        m_document(document),
        m_sceneFor(std::move(sceneFor)),
        m_placementStage(PlacementStage::None),
        m_waitingSourceMarker(nullptr) {}

void TriggerManager::registerScene(MapScene* scene) {
    if (!scene) {
        return;
    }

    connect(scene, &MapScene::tileClicked, this,
            [this, scene](const QPoint& tile, Qt::MouseButton button) {
                handleTileClicked(scene, tile, button);
            });
    connect(scene, &MapScene::cancelRequested, this, &TriggerManager::cancelPlacement);
    connect(scene, &MapScene::currentLayerChanged, this, [this, scene](int layer) {
        setMarkersVisible(scene, layer == EditorConfig::TRIGGER_LAYER);
    });
}

void TriggerManager::unregisterScene(MapScene* scene) { m_markers.remove(scene); }

bool TriggerManager::isPlacementActive() const { return m_placementStage != PlacementStage::None; }

void TriggerManager::startPlacement(ZoneType sourceZone, int sourceSubZoneId, ZoneType targetZone,
                                    int targetSubZoneId) {
    if (isPlacementActive()) {
        emit errorOccurred("Cancela o termina el trigger actual antes de iniciar otro.");
        return;
    }
    if (!m_sceneFor(sourceZone, sourceSubZoneId) || !m_sceneFor(targetZone, targetSubZoneId)) {
        emit errorOccurred(
                "No se pudo iniciar el trigger: la subzona de origen o destino no es válida.");
        return;
    }

    m_source = MapLocation{sourceZone, sourceSubZoneId, QPoint()};
    m_target = MapLocation{targetZone, targetSubZoneId, QPoint()};
    m_placementStage = PlacementStage::Source;

    // The window owns the current layer: it applies it to the scene it shows
    emit layerChangeRequested(EditorConfig::TRIGGER_LAYER);
}

void TriggerManager::handleTileClicked(MapScene* scene, QPoint tile, Qt::MouseButton button) {
    if (!isPlacementActive()) {
        // Outside a placement, right click erases the trigger on that tile
        if (button == Qt::RightButton) {
            removeTriggerAt(scene, tile);
        }
        return;
    }

    if (button == Qt::RightButton) {
        cancelPlacement();
        return;
    }
    if (button != Qt::LeftButton) {
        return;
    }

    if (m_placementStage == PlacementStage::Source &&
        scene == m_sceneFor(m_source.zone, m_source.subZoneId)) {
        // One tile can only take the player to one place
        if (m_document.triggerFrom(MapLocation{m_source.zone, m_source.subZoneId, tile})) {
            emit errorOccurred("Ese tile ya es el origen de otro trigger.");
            return;
        }

        m_source.tile = tile;
        m_waitingSourceMarker = createMarker(scene, tile, SOURCE_COLOR, sourceLabel(m_target));
        m_placementStage = PlacementStage::Destination;

        emit subZoneChangeRequested(m_target.zone, m_target.subZoneId);
        emit layerChangeRequested(EditorConfig::TRIGGER_LAYER);
        return;
    }

    if (m_placementStage == PlacementStage::Destination &&
        scene == m_sceneFor(m_target.zone, m_target.subZoneId)) {
        finishPlacement(tile);
    }
}

void TriggerManager::finishPlacement(QPoint destinationTile) {
    m_target.tile = destinationTile;
    const Trigger trigger{m_source, m_target};
    if (!m_document.addTrigger(trigger)) {
        emit errorOccurred("No se pudo crear el trigger en el mapa.");
        cancelPlacement();
        return;
    }

    // The new trigger is drawn with the rest of the markers of both subzones
    delete m_waitingSourceMarker;
    m_waitingSourceMarker = nullptr;
    clearPlacementState();
    rebuildMarkers(trigger.from.zone, trigger.from.subZoneId);
    rebuildMarkers(trigger.to.zone, trigger.to.subZoneId);
}

void TriggerManager::cancelPlacement() {
    if (!isPlacementActive()) {
        return;
    }

    const MapLocation source = m_source;
    delete m_waitingSourceMarker;
    m_waitingSourceMarker = nullptr;
    clearPlacementState();
    emit subZoneChangeRequested(source.zone, source.subZoneId);
}

void TriggerManager::removeTriggerAt(MapScene* scene, QPoint tile) {
    const std::optional<MapLocation> location = locationOf(scene, tile);
    if (!location) {
        return;
    }

    // Both ends of the removed trigger have to be redrawn
    const std::optional<Trigger> removed = m_document.removeTriggerAt(*location);
    if (removed) {
        rebuildMarkers(removed->from.zone, removed->from.subZoneId);
        rebuildMarkers(removed->to.zone, removed->to.subZoneId);
    }
}

void TriggerManager::clearPlacementState() {
    m_placementStage = PlacementStage::None;
    m_source = MapLocation{};
    m_target = MapLocation{};
}

std::optional<MapLocation> TriggerManager::locationOf(MapScene* scene, QPoint tile) const {
    // A scene only knows its subzone (not its zone), so its zone is found by asking which zone
    // draws that subzone with this scene
    const int subZoneId = scene->subZone().id();
    for (const ZoneInfo& info: ALL_ZONES) {
        if (m_sceneFor(info.type, subZoneId) == scene) {
            return MapLocation{info.type, subZoneId, tile};
        }
    }
    return std::nullopt;
}

void TriggerManager::rebuildAllMarkers() {
    for (const ZoneInfo& info: ALL_ZONES) {
        for (const std::unique_ptr<SubZone>& subZone: m_document.zone(info.type).subZones()) {
            rebuildMarkers(info.type, subZone->id());
        }
    }
}

void TriggerManager::rebuildMarkers(ZoneType zone, int subZoneId) {
    MapScene* scene = m_sceneFor(zone, subZoneId);
    if (!scene) {
        return;  // A zone that is not in the map has nothing to draw
    }

    QVector<QGraphicsRectItem*>& markers = m_markers[scene];
    qDeleteAll(markers);
    markers.clear();

    for (const Trigger& trigger: m_document.triggers()) {
        if (trigger.from.zone == zone && trigger.from.subZoneId == subZoneId) {
            markers.append(
                    createMarker(scene, trigger.from.tile, SOURCE_COLOR, sourceLabel(trigger.to)));
        }
        if (trigger.to.zone == zone && trigger.to.subZoneId == subZoneId) {
            markers.append(createMarker(scene, trigger.to.tile, DESTINATION_COLOR,
                                        destinationLabel(trigger.from)));
        }
    }
}

void TriggerManager::setMarkersVisible(MapScene* scene, bool visible) {
    for (QGraphicsRectItem* marker: m_markers.value(scene)) {
        marker->setVisible(visible);
    }
    if (m_waitingSourceMarker && m_waitingSourceMarker->scene() == scene) {
        m_waitingSourceMarker->setVisible(visible);
    }
}

QGraphicsRectItem* TriggerManager::createMarker(MapScene* scene, QPoint tile, const QColor& color,
                                                const QString& label) {
    QGraphicsRectItem* marker =
            new QGraphicsRectItem(Grid::tileAreaToScene(QRect(tile, QSize(1, 1))));
    QColor fillColor = color;
    fillColor.setAlpha(MARKER_FILL_ALPHA);
    marker->setBrush(fillColor);
    marker->setPen(QPen(color, MARKER_OUTLINE_WIDTH));
    marker->setToolTip(label);
    marker->setZValue(ZOrder::TRIGGER_MARKERS);
    marker->setAcceptedMouseButtons(Qt::NoButton);  // Clicks reach the scene below
    marker->setVisible(scene->currentLayer() == EditorConfig::TRIGGER_LAYER);
    scene->addItem(marker);
    return marker;
}
