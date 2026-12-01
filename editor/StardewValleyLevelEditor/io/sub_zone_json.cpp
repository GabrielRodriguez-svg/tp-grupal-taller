#include "io/sub_zone_json.h"

#include <QJsonArray>
#include <QJsonValue>
#include <QPoint>
#include <QRect>
#include <QString>
#include <QVector>
#include <optional>
#include <utility>

#include "core/editor_config.h"
#include "core/tile_ref.h"
#include "model/prefab_placement.h"

QJsonObject SubZoneJson::toJson(const SubZone& subZone, const AssetLibrary& assets) {
    QJsonObject subZoneObject;
    subZoneObject["subzone"] = subZone.id();

    const QSize size = subZone.size();
    QJsonArray layersArray;
    for (int layer = 0; layer < EditorConfig::LAYER_COUNT; ++layer) {
        QJsonArray tiles2DArray;
        for (int y = 0; y < size.height(); ++y) {
            QJsonArray rowArray;
            for (int x = 0; x < size.width(); ++x) {
                rowArray.append(subZone.tileAt(layer, QPoint(x, y)).toString());
            }
            tiles2DArray.append(rowArray);
        }

        QJsonObject layerObject;
        layerObject["type"] = layer;
        layerObject["tiles"] = tiles2DArray;
        layersArray.append(layerObject);
    }

    QJsonArray prefabPlacementsArray;
    for (const PrefabPlacement& placement: subZone.prefabPlacements()) {
        QJsonObject prefabPlacement;
        prefabPlacement["tilesetId"] = placement.tilesetId;
        prefabPlacement["prefabId"] = placement.prefabId;
        prefabPlacement["layer"] = placement.layer;
        prefabPlacement["x"] = placement.area.x();
        prefabPlacement["y"] = placement.area.y();
        prefabPlacementsArray.append(prefabPlacement);
    }

    subZoneObject["layers"] = layersArray;
    subZoneObject["prefabPlacements"] = prefabPlacementsArray;

    QJsonArray collisionArray;
    for (int y = 0; y < size.height(); ++y) {
        QString row;
        for (int x = 0; x < size.width(); ++x) {
            row += subZone.isSolid(QPoint(x, y), assets) ? '1' : '0';
        }
        collisionArray.append(row);
    }
    subZoneObject["collision"] = collisionArray;
    return subZoneObject;
}

bool SubZoneJson::fromJson(const QJsonObject& subZoneObject, QSize dataSize,
                           const AssetLibrary& assets, SubZone& outSubZone, QString& errorMessage) {
    const int width = dataSize.width();
    const int height = dataSize.height();
    if (width < 1 || width > outSubZone.size().width() || height < 1 ||
        height > outSubZone.size().height()) {
        errorMessage = "Las dimensiones de la subzona no son válidas.";
        return false;
    }

    const QJsonArray layersArray = subZoneObject.value("layers").toArray();
    if (layersArray.size() != EditorConfig::LAYER_COUNT) {
        errorMessage = "La subzona no contiene todas las capas esperadas.";
        return false;
    }

    // Everything is read into a new subzone first, so the output one is only changed if the
    // whole subzone is valid
    SubZone loadedSubZone(outSubZone.id(), outSubZone.size());
    QVector<bool> foundLayers(EditorConfig::LAYER_COUNT, false);

    for (const QJsonValue& layerValue: layersArray) {

        // INVALID Layer format
        if (!layerValue.isObject()) {
            errorMessage = "Una capa de la subzona tiene un formato inválido.";
            return false;
        }

        // INVALID or DUPLICATED Layer
        const QJsonObject layerObject = layerValue.toObject();
        const int layerIndex = layerObject.value("type").toInt(-1);
        if (layerIndex < 0 || layerIndex >= EditorConfig::LAYER_COUNT ||
            foundLayers.at(layerIndex)) {
            errorMessage = "La subzona contiene un índice de capa inválido o duplicado.";
            return false;
        }

        // INVALID Amount of rows (Height)
        const QJsonArray rows = layerObject.value("tiles").toArray();
        if (rows.size() != height) {
            errorMessage = "Una capa no coincide con la altura indicada.";
            return false;
        }

        for (int y = 0; y < height; ++y) {

            // INVALID Row format
            const QJsonValue rowValue = rows.at(y);
            if (!rowValue.isArray()) {
                errorMessage = "Una fila de tiles tiene un formato inválido.";
                return false;
            }

            // INVALID Amount of columns (Widht)
            const QJsonArray row = rowValue.toArray();
            if (row.size() != width) {
                errorMessage = "Una capa no coincide con el ancho indicado.";
                return false;
            }

            for (int x = 0; x < width; ++x) {

                // INVALID Tile ID
                const QJsonValue tileValue = row.at(x);
                if (!tileValue.isString()) {
                    errorMessage = "La capa contiene un identificador de tile inválido.";
                    return false;
                }

                // INVALID Tile format
                const QString tileString = tileValue.toString();
                const std::optional<TileRef> tileRef = TileRef::parse(tileString);
                if (!tileRef) {
                    errorMessage = "Una referencia a un tile debe tener el formato tilesetId:x,y.";
                    return false;
                }
                if (tileRef->isEmpty()) {
                    continue;
                }

                loadedSubZone.paintTile(layerIndex, QPoint(x, y), *tileRef);
            }
        }
        foundLayers[layerIndex] = true;
    }

    if (foundLayers.contains(false)) {
        errorMessage = "La subzona no contiene todas las capas esperadas.";
        return false;
    }

    // INVALID PrefabPlacements json
    const QJsonValue placementsValue = subZoneObject.value("prefabPlacements");
    if (!placementsValue.isUndefined() && !placementsValue.isArray()) {
        errorMessage = "El campo prefabPlacements debe ser un arreglo.";
        return false;
    }

    const QJsonArray placements = placementsValue.toArray();
    for (const QJsonValue& placementValue: placements) {

        // INVALID PrefabPlacement format
        if (!placementValue.isObject()) {
            errorMessage = "Una entrada de prefabPlacements no es un objeto.";
            return false;
        }

        const QJsonObject placement = placementValue.toObject();
        const QString tilesetId = placement.value("tilesetId").toString();
        const QString prefabId = placement.value("prefabId").toString();
        const int layer = placement.value("layer").toInt(-1);
        const int originX = placement.value("x").toInt(-1);
        const int originY = placement.value("y").toInt(-1);
        const PrefabDefinition* prefab = assets.prefab(tilesetId, prefabId);
        const QRect area =
                prefab ? QRect(originX, originY, prefab->widthTiles, prefab->heightTiles) : QRect();
        if (!prefab || originX < 0 || originY < 0 || area.right() >= width ||
            area.bottom() >= height ||
            !loadedSubZone.restorePrefabPlacement(layer, area, tilesetId, prefabId)) {
            errorMessage = "Un prefab colocado tiene un ID, una capa o una posición inválidos.";
            return false;
        }
    }

    outSubZone = std::move(loadedSubZone);
    return true;
}
