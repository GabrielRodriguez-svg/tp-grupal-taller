#include "tools/trigger_manager.h"

#include <QColor>
#include <QFont>
#include <QGraphicsRectItem>
#include <QGraphicsScene>
#include <QGraphicsTextItem>
#include <QJsonObject>
#include <QPen>

#include "core/editor_config.h"
#include "scene/map_scene.h"

TriggerManager::TriggerManager(QObject* parent):
        QObject(parent), m_placementStage(PlacementStage::None), m_nextTriggerId(1) {}

void TriggerManager::registerScene(MapScene* scene) {
    if (!scene || m_scenes.contains(scene)) {
        return;
    }

    m_scenes.append(scene);
    connect(scene, &MapScene::areaSelected, this,
            [this, scene](const QRect& area) { handleAreaSelected(scene, area); });
    connect(scene, &MapScene::areaSelectionCancelled, this, &TriggerManager::cancelPlacement);
    connect(scene, &MapScene::tileRightClicked, this, [this, scene](const QPoint& position) {
        handleTriggerTileRightClicked(scene, position);
    });
    connect(scene, &MapScene::currentLayerChanged, this, [this, scene](int layer) {
        bool visible = layer == EditorConfig::TRIGGER_LAYER;
        for (TriggerConnection& connection: m_connections) {
            if (connection.sourceOverlay.scene == scene) {
                setOverlayVisible(connection.sourceOverlay, visible);
            }
            if (connection.destinationOverlay.scene == scene) {
                setOverlayVisible(connection.destinationOverlay, visible);
            }
        }
        if (m_pendingSourceOverlay.scene == scene) {
            setOverlayVisible(m_pendingSourceOverlay, visible);
        }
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
        source.zoneType < 0 || target.zoneType < 0 || source.subZoneId < 1 ||
        target.subZoneId < 1) {
        emit errorOccurred(
                "No se pudo iniciar el trigger: la subzona de origen o destino no es valida.");
        return;
    }

    m_source = source;
    m_target = target;
    m_sourceArea = QRect();
    m_placementStage = PlacementStage::SourceArea;

    source.scene->setCurrentLayer(EditorConfig::TRIGGER_LAYER);
    source.scene->beginAreaSelection(QString("Hacia: %1").arg(target.label), QColor(220, 45, 45));
    emit layerChangeRequested(EditorConfig::TRIGGER_LAYER);
}

void TriggerManager::handleAreaSelected(MapScene* scene, const QRect& area) {
    if (m_placementStage == PlacementStage::SourceArea && scene == m_source.scene) {
        if (!canPlaceSourceArea(scene, area)) {
            emit errorOccurred(
                    "El area seleccionada se superpone con otro trigger de esta subzona.");
            cancelPlacement();
            return;
        }

        m_sourceArea = area;
        m_pendingSourceOverlay =
                createOverlay(m_source.scene, area, QString("Hacia: %1").arg(m_target.label),
                              QColor(220, 45, 45));
        m_placementStage = PlacementStage::DestinationArea;

        emit subZoneChangeRequested(m_target.zoneIndex, m_target.subZoneId);
        m_target.scene->setCurrentLayer(EditorConfig::TRIGGER_LAYER);
        emit layerChangeRequested(EditorConfig::TRIGGER_LAYER);
        m_target.scene->beginAreaSelection(QString("Desde: %1").arg(m_source.label),
                                           QColor(35, 175, 75), area.size());
        return;
    }

    if (m_placementStage == PlacementStage::DestinationArea && scene == m_target.scene) {
        finishPlacement(area);
    }
}

void TriggerManager::finishPlacement(const QRect& destinationArea) {
    if (destinationArea.isEmpty() || destinationArea.size() != m_sourceArea.size()) {
        cancelPlacement();
        return;
    }

    TriggerConnection connection;
    connection.id = m_nextTriggerId++;
    connection.source = m_source;
    connection.target = m_target;
    connection.sourceArea = m_sourceArea;
    connection.destinationArea = destinationArea;
    connection.sourceOverlay = m_pendingSourceOverlay;
    connection.destinationOverlay =
            createOverlay(m_target.scene, destinationArea, QString("Desde: %1").arg(m_source.label),
                          QColor(35, 175, 75));
    m_connections.append(connection);
    m_pendingSourceOverlay = TriggerOverlay{};
    clearPlacementState();
}

void TriggerManager::cancelPlacement() {
    if (!isPlacementActive()) {
        return;
    }

    const TriggerEndpoint source = m_source;
    source.scene->cancelAreaSelection();
    deleteOverlay(m_pendingSourceOverlay);
    if (m_target.scene && m_target.scene != source.scene) {
        m_target.scene->cancelAreaSelection();
    }

    clearPlacementState();
    emit subZoneChangeRequested(source.zoneIndex, source.subZoneId);
}

void TriggerManager::removeTriggerPair(int triggerId) {
    for (int i = m_connections.size() - 1; i >= 0; --i) {
        TriggerConnection& connection = m_connections[i];
        if (connection.id != triggerId) {
            continue;
        }
        deleteOverlay(connection.sourceOverlay);
        deleteOverlay(connection.destinationOverlay);
        m_connections.removeAt(i);
    }
}

void TriggerManager::addLoadedConnection(const TriggerEndpoint& source,
                                         const TriggerEndpoint& target, const QRect& sourceArea,
                                         const QRect& destinationArea) {
    if (!source.scene || !target.scene || sourceArea.isEmpty() ||
        sourceArea.size() != destinationArea.size()) {
        return;
    }

    TriggerConnection connection;
    connection.id = m_nextTriggerId++;
    connection.source = source;
    connection.target = target;
    connection.sourceArea = sourceArea;
    connection.destinationArea = destinationArea;
    connection.sourceOverlay = createOverlay(
            source.scene, sourceArea, QString("Hacia: %1").arg(target.label), QColor(220, 45, 45));
    connection.destinationOverlay =
            createOverlay(target.scene, destinationArea, QString("Desde: %1").arg(source.label),
                          QColor(35, 175, 75));
    m_connections.append(connection);
}

QJsonArray TriggerManager::triggersForSubZone(int zoneType, int subZoneId) const {
    QJsonArray triggers;
    for (const TriggerConnection& connection: m_connections) {
        if (connection.source.zoneType != zoneType || connection.source.subZoneId != subZoneId) {
            continue;
        }
        for (int y = 0; y < connection.sourceArea.height(); ++y) {
            for (int x = 0; x < connection.sourceArea.width(); ++x) {
                QJsonObject destination;
                destination["type"] = connection.target.zoneType;
                destination["subzone"] = connection.target.subZoneId;
                destination["x"] = connection.destinationArea.x() + x;
                destination["y"] = connection.destinationArea.y() + y;

                QJsonObject trigger;
                trigger["x"] = connection.sourceArea.x() + x;
                trigger["y"] = connection.sourceArea.y() + y;
                trigger["to"] = destination;
                triggers.append(trigger);
            }
        }
    }
    return triggers;
}

void TriggerManager::handleTriggerTileRightClicked(MapScene* scene, const QPoint& tilePosition) {
    for (int i = m_connections.size() - 1; i >= 0; --i) {
        const TriggerConnection& connection = m_connections.at(i);
        const bool onSource = connection.sourceOverlay.scene == scene &&
                              connection.sourceArea.contains(tilePosition);
        const bool onDestination = connection.destinationOverlay.scene == scene &&
                                   connection.destinationArea.contains(tilePosition);
        if (onSource || onDestination) {
            removeTriggerPair(connection.id);
            return;
        }
    }
}

bool TriggerManager::canPlaceSourceArea(MapScene* scene, const QRect& area) const {
    if (area.isEmpty() || area.x() < 0 || area.y() < 0 ||
        area.x() + area.width() > EditorConfig::MAP_WIDTH ||
        area.y() + area.height() > EditorConfig::MAP_HEIGHT) {
        return false;
    }

    if (std::any_of(m_connections.begin(), m_connections.end(),
                    [&scene, &area](const TriggerConnection& connection) {
                        return connection.source.scene == scene &&
                               connection.sourceArea.intersects(area);
                    })) {
        return false;
    }
    return true;
}

TriggerManager::TriggerOverlay TriggerManager::createOverlay(MapScene* scene, const QRect& area,
                                                             const QString& label,
                                                             const QColor& color) {
    TriggerOverlay overlay;
    overlay.scene = scene;
    overlay.area = area;
    overlay.outline = scene->addRect(QRectF(), QPen(color, 2), Qt::NoBrush);
    overlay.labelBackground = scene->addRect(QRectF(), Qt::NoPen, QColor(25, 25, 25, 190));
    overlay.label = scene->addText(label, QFont("Arial", 6));
    overlay.outline->setZValue(9000);
    overlay.labelBackground->setZValue(9001);
    overlay.label->setZValue(9002);
    overlay.outline->setAcceptedMouseButtons(Qt::NoButton);
    overlay.labelBackground->setAcceptedMouseButtons(Qt::NoButton);
    overlay.label->setAcceptedMouseButtons(Qt::NoButton);
    overlay.label->setDefaultTextColor(Qt::white);

    const QRectF sceneRect(area.x() * EditorConfig::TILE_SIZE, area.y() * EditorConfig::TILE_SIZE,
                           area.width() * EditorConfig::TILE_SIZE,
                           area.height() * EditorConfig::TILE_SIZE);
    overlay.outline->setRect(sceneRect);
    const QRectF textBounds = overlay.label->boundingRect();
    const QPointF textPosition(sceneRect.center().x() - textBounds.width() / 2,
                               sceneRect.center().y() - textBounds.height() / 2);
    overlay.label->setPos(textPosition);
    overlay.labelBackground->setRect(
            QRectF(textPosition, textBounds.size()).adjusted(-3, -2, 3, 2));
    setOverlayVisible(overlay, scene->currentLayer() == EditorConfig::TRIGGER_LAYER);
    return overlay;
}

void TriggerManager::deleteOverlay(TriggerOverlay& overlay) {
    if (!overlay.scene) {
        return;
    }
    if (overlay.outline) {
        overlay.scene->removeItem(overlay.outline);
        delete overlay.outline;
    }
    if (overlay.labelBackground) {
        overlay.scene->removeItem(overlay.labelBackground);
        delete overlay.labelBackground;
    }
    if (overlay.label) {
        overlay.scene->removeItem(overlay.label);
        delete overlay.label;
    }
    overlay = TriggerOverlay{};
}

void TriggerManager::setOverlayVisible(TriggerOverlay& overlay, bool visible) {
    if (overlay.outline) {
        overlay.outline->setVisible(visible);
        overlay.labelBackground->setVisible(visible);
        overlay.label->setVisible(visible);
    }
}

void TriggerManager::clearPlacementState() {
    m_placementStage = PlacementStage::None;
    m_source = TriggerEndpoint{};
    m_target = TriggerEndpoint{};
    m_sourceArea = QRect();
}
