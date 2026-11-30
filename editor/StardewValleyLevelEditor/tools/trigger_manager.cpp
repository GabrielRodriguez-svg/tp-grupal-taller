#include "tools/trigger_manager.h"

#include <QColor>
#include <QJsonObject>
#include <algorithm>

#include "core/editor_config.h"
#include "scene/map_scene.h"
#include "scene/trigger_marker_item.h"

namespace {
const QColor SOURCE_COLOR(220, 45, 45);
const QColor DESTINATION_COLOR(35, 175, 75);

QString sourceLabel(const TriggerEndpoint& target) {
    return QString("Hacia: %1").arg(target.label);
}

QString destinationLabel(const TriggerEndpoint& source) {
    return QString("Desde: %1").arg(source.label);
}
}  // namespace

TriggerManager::TriggerManager(QObject* parent):
        QObject(parent),
        m_placementStage(PlacementStage::None),
        m_nextTriggerId(1),
        m_waitingSourceMarker(nullptr) {}

void TriggerManager::registerScene(MapScene* scene) {
    if (!scene || m_scenes.contains(scene)) {
        return;
    }

    m_scenes.append(scene);
    connect(scene, &MapScene::tileClicked, this,
            [this, scene](const QPoint& tile, Qt::MouseButton button) {
                handleTileClicked(scene, tile, button);
            });
    connect(scene, &MapScene::cancelRequested, this, &TriggerManager::cancelPlacement);
    connect(scene, &MapScene::currentLayerChanged, this, [this, scene](int layer) {
        setMarkersVisible(scene, layer == EditorConfig::TRIGGER_LAYER);
    });
}

void TriggerManager::unregisterScene(MapScene* scene) {
    if (!scene) {
        return;
    }

    for (int i = m_connections.size() - 1; i >= 0; --i) {
        const TriggerConnection& connection = m_connections.at(i);
        if (connection.source.scene == scene || connection.target.scene == scene) {
            removeTriggerPair(connection.id);
        }
    }
    m_scenes.removeAll(scene);
}

bool TriggerManager::isPlacementActive() const { return m_placementStage != PlacementStage::None; }

void TriggerManager::startPlacement(const TriggerEndpoint& source, const TriggerEndpoint& target) {
    if (isPlacementActive()) {
        emit errorOccurred("Cancela o termina el trigger actual antes de iniciar otro.");
        return;
    }
    if (!source.scene || !target.scene || source.zoneIndex < 0 || target.zoneIndex < 0 ||
        source.subZoneId < 1 || target.subZoneId < 1) {
        emit errorOccurred(
                "No se pudo iniciar el trigger: la subzona de origen o destino no es valida.");
        return;
    }

    m_source = source;
    m_target = target;
    m_placementStage = PlacementStage::Source;

    source.scene->setCurrentLayer(EditorConfig::TRIGGER_LAYER);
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

    if (m_placementStage == PlacementStage::Source && scene == m_source.scene) {
        // One tile can only take the player to one place
        if (isSourceTile(scene, tile)) {
            emit errorOccurred("Ese tile ya es el origen de otro trigger.");
            return;
        }

        m_sourceTile = tile;
        m_waitingSourceMarker = createMarker(scene, tile, SOURCE_COLOR, sourceLabel(m_target));
        m_placementStage = PlacementStage::Destination;

        emit subZoneChangeRequested(m_target.zoneIndex, m_target.subZoneId);
        m_target.scene->setCurrentLayer(EditorConfig::TRIGGER_LAYER);
        emit layerChangeRequested(EditorConfig::TRIGGER_LAYER);
        return;
    }

    if (m_placementStage == PlacementStage::Destination && scene == m_target.scene) {
        finishPlacement(tile);
    }
}

void TriggerManager::finishPlacement(QPoint destinationTile) {
    TriggerConnection connection;
    connection.id = m_nextTriggerId++;
    connection.source = m_source;
    connection.target = m_target;
    connection.sourceTile = m_sourceTile;
    connection.destinationTile = destinationTile;
    connection.sourceMarker = m_waitingSourceMarker;
    connection.destinationMarker = createMarker(m_target.scene, destinationTile, DESTINATION_COLOR,
                                                destinationLabel(m_source));
    m_connections.append(connection);

    m_waitingSourceMarker = nullptr;
    clearPlacementState();
}

void TriggerManager::cancelPlacement() {
    if (!isPlacementActive()) {
        return;
    }

    const TriggerEndpoint source = m_source;
    delete m_waitingSourceMarker;
    m_waitingSourceMarker = nullptr;
    clearPlacementState();
    emit subZoneChangeRequested(source.zoneIndex, source.subZoneId);
}

void TriggerManager::removeTriggerPair(int triggerId) {
    for (int i = m_connections.size() - 1; i >= 0; --i) {
        const TriggerConnection& connection = m_connections.at(i);
        if (connection.id != triggerId) {
            continue;
        }
        delete connection.sourceMarker;
        delete connection.destinationMarker;
        m_connections.removeAt(i);
    }
}

void TriggerManager::addLoadedConnection(const TriggerEndpoint& source,
                                         const TriggerEndpoint& target, QPoint sourceTile,
                                         QPoint destinationTile) {
    if (!source.scene || !target.scene || isSourceTile(source.scene, sourceTile)) {
        return;
    }

    TriggerConnection connection;
    connection.id = m_nextTriggerId++;
    connection.source = source;
    connection.target = target;
    connection.sourceTile = sourceTile;
    connection.destinationTile = destinationTile;
    connection.sourceMarker =
            createMarker(source.scene, sourceTile, SOURCE_COLOR, sourceLabel(target));
    connection.destinationMarker = createMarker(target.scene, destinationTile, DESTINATION_COLOR,
                                                destinationLabel(source));
    m_connections.append(connection);
}

QJsonArray TriggerManager::triggersForSubZone(ZoneType zoneType, int subZoneId) const {
    QJsonArray triggers;
    for (const TriggerConnection& connection: m_connections) {
        if (connection.source.zoneType != zoneType || connection.source.subZoneId != subZoneId) {
            continue;
        }

        QJsonObject destination;
        destination["type"] = toInt(connection.target.zoneType);
        destination["subzone"] = connection.target.subZoneId;
        destination["x"] = connection.destinationTile.x();
        destination["y"] = connection.destinationTile.y();

        QJsonObject trigger;
        trigger["x"] = connection.sourceTile.x();
        trigger["y"] = connection.sourceTile.y();
        trigger["to"] = destination;
        triggers.append(trigger);
    }
    return triggers;
}

void TriggerManager::removeTriggerAt(MapScene* scene, QPoint tile) {
    for (int i = m_connections.size() - 1; i >= 0; --i) {
        const TriggerConnection& connection = m_connections.at(i);
        const bool onSource = connection.source.scene == scene && connection.sourceTile == tile;
        const bool onDestination =
                connection.target.scene == scene && connection.destinationTile == tile;
        if (onSource || onDestination) {
            removeTriggerPair(connection.id);
            return;
        }
    }
}

bool TriggerManager::isSourceTile(MapScene* scene, QPoint tile) const {
    return std::any_of(m_connections.begin(), m_connections.end(),
                       [scene, tile](const TriggerConnection& connection) {
                           return connection.source.scene == scene && connection.sourceTile == tile;
                       });
}

void TriggerManager::setMarkersVisible(MapScene* scene, bool visible) {
    for (const TriggerConnection& connection: m_connections) {
        if (connection.source.scene == scene) {
            connection.sourceMarker->setVisible(visible);
        }
        if (connection.target.scene == scene) {
            connection.destinationMarker->setVisible(visible);
        }
    }
    if (m_waitingSourceMarker && m_source.scene == scene) {
        m_waitingSourceMarker->setVisible(visible);
    }
}

TriggerMarkerItem* TriggerManager::createMarker(MapScene* scene, QPoint tile, const QColor& color,
                                                const QString& label) {
    TriggerMarkerItem* marker = new TriggerMarkerItem(tile, color, label);
    marker->setVisible(scene->currentLayer() == EditorConfig::TRIGGER_LAYER);
    scene->addItem(marker);
    return marker;
}

void TriggerManager::clearPlacementState() {
    m_placementStage = PlacementStage::None;
    m_source = TriggerEndpoint{};
    m_target = TriggerEndpoint{};
    m_sourceTile = QPoint();
}
