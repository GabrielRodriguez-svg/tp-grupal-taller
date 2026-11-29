#include "io/map_serializer.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QHash>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QPixmap>
#include <QSaveFile>
#include <QSet>
#include <optional>
#include <utility>

#include "core/editor_config.h"
#include "core/tile_ref.h"
#include "scene/map_scene.h"
#include "tools/trigger_manager.h"

namespace {
QHash<QString, QPixmap> buildTileImageLookup(const AssetCatalog::CategoryMap& catalog) {
    QHash<QString, QPixmap> tileImages;

    for (const QList<AssetCatalog::TilesetRow>& rows: catalog) {
        for (const AssetCatalog::TilesetRow& row: rows) {
            for (const TilesetDefinition& definition: row) {
                const QPixmap spritesheetImage(definition.imagePath);
                if (spritesheetImage.isNull()) {
                    continue;
                }

                for (int y = 0; y < definition.rows; ++y) {
                    for (int x = 0; x < definition.columns; ++x) {
                        const QString tileReference = TileRef{definition.id, x, y}.toString();
                        const QPixmap tileImage = spritesheetImage.copy(
                                x * definition.tileSize, y * definition.tileSize,
                                definition.tileSize, definition.tileSize);
                        if (!tileImage.isNull()) {
                            tileImages.insert(tileReference, tileImage);
                        }
                    }
                }
            }
        }
    }

    return tileImages;
}

QHash<QString, PrefabDefinition> buildPrefabLookup(const AssetCatalog::CategoryMap& catalog) {
    QHash<QString, PrefabDefinition> prefabs;

    for (const QList<AssetCatalog::TilesetRow>& rows: catalog) {
        for (const AssetCatalog::TilesetRow& row: rows) {
            for (const TilesetDefinition& definition: row) {
                for (const PrefabDefinition& prefab: definition.prefabs) {
                    prefabs.insert(prefabKey(definition.id, prefab.id), prefab);
                }
            }
        }
    }

    return prefabs;
}

bool writeJsonFile(const QString& filePath, const QJsonDocument& document, QString& errorMessage) {
    QSaveFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        errorMessage = file.errorString();
        return false;
    }

    const QByteArray jsonData = document.toJson(QJsonDocument::Indented);
    if (file.write(jsonData) != jsonData.size()) {
        errorMessage = file.errorString();
        file.cancelWriting();
        return false;
    }
    if (!file.commit()) {
        errorMessage = file.errorString();
        return false;
    }
    return true;
}

bool readJsonObject(const QString& filePath, QJsonObject& outObject, QString& errorMessage) {
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly)) {
        errorMessage = QString("No se pudo abrir \"%1\": %2").arg(filePath, file.errorString());
        return false;
    }

    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
        errorMessage = QString("El archivo \"%1\" no es un JSON válido: %2")
                               .arg(filePath, parseError.errorString());
        return false;
    }

    outObject = document.object();
    return true;
}

void cleanupLoadedZones(QVector<LoadedZoneData>& zones) {
    for (LoadedZoneData& zone: zones) {
        for (LoadedSubZoneData& subZone: zone.subZones) {
            delete subZone.scene;
            subZone.scene = nullptr;
        }
        zone.subZones.clear();
    }
    zones.clear();
}
}  // namespace

bool MapSerializer::saveMap(const QString& outputDirectory, const QString& mapName,
                            const QVector<ZoneType>& zoneTypes,
                            const QVector<QVector<QPair<int, MapScene*>>>& zoneSubZones,
                            const TriggerManager* triggerManager, QString& errorMessage) {
    if (zoneTypes.size() != zoneSubZones.size()) {
        errorMessage = "La cantidad de zonas no coincide con los datos del editor.";
        return false;
    }

    QDir directory(outputDirectory);
    if (!directory.exists() && !directory.mkpath(".")) {
        errorMessage = "No se pudo crear la carpeta de destino.";
        return false;
    }

    QJsonArray zonesArray;
    for (int i = 0; i < zoneTypes.size(); ++i) {
        const ZoneType zoneType = zoneTypes.at(i);
        const QString fileName = zoneInfo(zoneType).fileName;
        const QVector<QPair<int, MapScene*>>& subZones = zoneSubZones.at(i);

        QJsonObject zoneObject;
        zoneObject["format_version"] = 3;
        zoneObject["type"] = toInt(zoneType);
        zoneObject["width"] = EditorConfig::MAP_WIDTH;
        zoneObject["height"] = EditorConfig::MAP_HEIGHT;

        QJsonArray subZonesArray;
        for (const QPair<int, MapScene*>& subZone: subZones) {
            QJsonObject subZoneObject = subZone.second->generateSubZoneJson();
            subZoneObject["triggers"] = triggerManager->triggersForSubZone(zoneType, subZone.first);
            subZonesArray.append(subZoneObject);
        }
        zoneObject["subzones"] = subZonesArray;

        if (!writeJsonFile(directory.filePath(fileName), QJsonDocument(zoneObject), errorMessage)) {
            errorMessage = QString("No se pudo guardar \"%1\": %2").arg(fileName, errorMessage);
            return false;
        }

        QJsonObject zoneReference;
        zoneReference["file"] = fileName;
        zonesArray.append(zoneReference);
    }

    QJsonObject mapObject;
    mapObject["format_version"] = 2;
    mapObject["id"] = 0;
    mapObject["name"] = mapName;
    mapObject["zones"] = zonesArray;

    if (!writeJsonFile(directory.filePath("map.json"), QJsonDocument(mapObject), errorMessage)) {
        errorMessage = QString("No se pudo guardar map.json: %1").arg(errorMessage);
        return false;
    }

    return true;
}

bool MapSerializer::loadMap(const QString& mapFilePath,
                            const AssetCatalog::CategoryMap& assetCatalog, QObject* sceneParent,
                            LoadedMapData& outData, QString& errorMessage) {
    QJsonObject mapObject;
    if (!readJsonObject(mapFilePath, mapObject, errorMessage)) {
        return false;
    }

    if (mapObject.value("format_version").toInt(-1) != 2) {
        errorMessage = "Solo se pueden cargar mapas con format_version 2 en map.json.";
        return false;
    }

    const QJsonArray zonesArray = mapObject.value("zones").toArray();
    if (zonesArray.isEmpty()) {
        errorMessage = "El archivo map.json no contiene zonas.";
        return false;
    }

    const QFileInfo mapFileInfo(mapFilePath);
    const QDir mapDirectory = mapFileInfo.absoluteDir();
    const QHash<QString, QPixmap> tileImages = buildTileImageLookup(assetCatalog);
    const QHash<QString, PrefabDefinition> prefabs = buildPrefabLookup(assetCatalog);

    MapDocument document;
    QVector<LoadedZoneData> loadedZones;
    QSet<int> seenZoneTypes;
    int unresolvedTileCount = 0;

    for (const QJsonValue& zoneRefValue: zonesArray) {
        if (!zoneRefValue.isObject()) {
            cleanupLoadedZones(loadedZones);
            errorMessage = "Una entrada de zona en map.json tiene formato inválido.";
            return false;
        }

        const QString zoneFileName = zoneRefValue.toObject().value("file").toString();
        if (zoneFileName.isEmpty()) {
            cleanupLoadedZones(loadedZones);
            errorMessage = "Falta el campo \"file\" en una zona de map.json.";
            return false;
        }

        QJsonObject zoneObject;
        if (!readJsonObject(mapDirectory.filePath(zoneFileName), zoneObject, errorMessage)) {
            cleanupLoadedZones(loadedZones);
            return false;
        }

        const int formatVersion = zoneObject.value("format_version").toInt(-1);
        const std::optional<ZoneType> zoneType =
                zoneTypeFromInt(zoneObject.value("type").toInt(-1));
        const int width = zoneObject.value("width").toInt(-1);
        const int height = zoneObject.value("height").toInt(-1);

        if (formatVersion != 3) {
            cleanupLoadedZones(loadedZones);
            errorMessage = QString("La zona \"%1\" debe tener format_version 3.").arg(zoneFileName);
            return false;
        }

        if (!zoneType || seenZoneTypes.contains(toInt(*zoneType))) {
            cleanupLoadedZones(loadedZones);
            errorMessage =
                    QString("La zona \"%1\" tiene un tipo inválido o duplicado.").arg(zoneFileName);
            return false;
        }
        seenZoneTypes.insert(toInt(*zoneType));

        if (width < 1 || width > EditorConfig::MAP_WIDTH || height < 1 ||
            height > EditorConfig::MAP_HEIGHT) {
            cleanupLoadedZones(loadedZones);
            errorMessage = QString("Las dimensiones de \"%1\" no son compatibles con el editor.")
                                   .arg(zoneFileName);
            return false;
        }

        const QJsonArray subZonesArray = zoneObject.value("subzones").toArray();
        if (subZonesArray.isEmpty()) {
            cleanupLoadedZones(loadedZones);
            errorMessage = QString("La zona \"%1\" no contiene subzonas.").arg(zoneFileName);
            return false;
        }

        LoadedZoneData zoneData;
        zoneData.type = *zoneType;
        zoneData.fileName = zoneFileName;

        for (const QJsonValue& subZoneValue: subZonesArray) {
            if (!subZoneValue.isObject()) {
                cleanupLoadedZones(loadedZones);
                errorMessage =
                        QString("Una subzona de \"%1\" tiene formato inválido.").arg(zoneFileName);
                return false;
            }

            const QJsonObject subZoneObject = subZoneValue.toObject();
            const int expectedId = zoneData.subZones.size() + 1;
            const int subZoneId = subZoneObject.value("subzone").toInt(-1);
            if (subZoneId != expectedId) {
                cleanupLoadedZones(loadedZones);
                errorMessage =
                        QString("Las subzonas de \"%1\" deben tener IDs consecutivos desde 1.")
                                .arg(zoneFileName);
                return false;
            }

            // Ids have to be consecutive from 1, so the new subzone gets this same id
            SubZone& subZone = document.zone(*zoneType).addSubZone(EditorConfig::MAP_SIZE);
            MapScene* scene = new MapScene(subZone, sceneParent);
            LoadedSubZoneData subZoneData;
            subZoneData.id = subZoneId;
            subZoneData.scene = scene;
            subZoneData.triggers = subZoneObject.value("triggers").toArray();
            zoneData.subZones.append(subZoneData);

            if (!scene->loadSubZoneJson(subZoneObject, width, height, tileImages, prefabs,
                                        unresolvedTileCount, errorMessage)) {
                cleanupLoadedZones(loadedZones);
                return false;
            }
        }

        loadedZones.append(zoneData);
    }

    // Placeholder for now as defined by the professor the zone house shouldn't be editable in the
    // editor if (seenZoneTypes.size() != static_cast<qsizetype>(ALL_ZONES.size())) {
    //     cleanupLoadedZones(loadedZones);
    //     errorMessage = "El mapa no contiene todas las zonas esperadas por el editor.";
    //     return false;
    // }

    document.setName(mapObject.value("name").toString("Mapa sin nombre"));
    outData.document = std::move(document);
    outData.mapDirectory = mapDirectory.absolutePath();
    outData.zones = loadedZones;
    outData.unresolvedTileCount = unresolvedTileCount;
    return true;
}
