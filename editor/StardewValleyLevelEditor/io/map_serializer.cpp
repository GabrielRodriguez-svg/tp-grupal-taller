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

#include "core/editor_config.h"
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
                        const QString tileReference =
                                QString("%1:%2,%3").arg(definition.id).arg(x).arg(y);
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
                    prefabs.insert(QString("%1/%2").arg(definition.id, prefab.id), prefab);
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
                            const QVector<MapZoneSpec>& zoneSpecs,
                            const QVector<QVector<QPair<int, MapScene*>>>& zoneSubZones,
                            const TriggerManager* triggerManager, QString& errorMessage) {
    if (zoneSpecs.size() != zoneSubZones.size()) {
        errorMessage = "La cantidad de zonas no coincide con los datos del editor.";
        return false;
    }

    QDir directory(outputDirectory);
    if (!directory.exists() && !directory.mkpath(".")) {
        errorMessage = "No se pudo crear la carpeta de destino.";
        return false;
    }

    QJsonArray zonesArray;
    for (int i = 0; i < zoneSpecs.size(); ++i) {
        const MapZoneSpec& spec = zoneSpecs.at(i);
        const QVector<QPair<int, MapScene*>>& subZones = zoneSubZones.at(i);

        QJsonObject zoneObject;
        zoneObject["format_version"] = 3;
        zoneObject["type"] = spec.type;
        zoneObject["width"] = EditorConfig::MAP_WIDTH;
        zoneObject["height"] = EditorConfig::MAP_HEIGHT;

        QJsonArray subZonesArray;
        for (const QPair<int, MapScene*>& subZone: subZones) {
            QJsonObject subZoneObject = subZone.second->generateSubZoneJson(subZone.first);
            subZoneObject["triggers"] =
                    triggerManager->triggersForSubZone(spec.type, subZone.first);
            subZonesArray.append(subZoneObject);
        }
        zoneObject["subzones"] = subZonesArray;

        if (!writeJsonFile(directory.filePath(spec.fileName), QJsonDocument(zoneObject),
                           errorMessage)) {
            errorMessage =
                    QString("No se pudo guardar \"%1\": %2").arg(spec.fileName, errorMessage);
            return false;
        }

        QJsonObject zoneReference;
        zoneReference["file"] = spec.fileName;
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

bool MapSerializer::loadMap(const QString& mapFilePath, const QVector<MapZoneSpec>& expectedZones,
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

    QVector<LoadedZoneData> loadedZones;
    QVector<bool> seenZoneTypes(expectedZones.size(), false);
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
        const int zoneType = zoneObject.value("type").toInt(-1);
        const int width = zoneObject.value("width").toInt(-1);
        const int height = zoneObject.value("height").toInt(-1);

        if (formatVersion != 3) {
            cleanupLoadedZones(loadedZones);
            errorMessage = QString("La zona \"%1\" debe tener format_version 3.").arg(zoneFileName);
            return false;
        }

        int expectedIndex = -1;
        for (int i = 0; i < expectedZones.size(); ++i) {
            if (expectedZones.at(i).type == zoneType) {
                expectedIndex = i;
                break;
            }
        }
        if (expectedIndex < 0 || seenZoneTypes.at(expectedIndex)) {
            cleanupLoadedZones(loadedZones);
            errorMessage =
                    QString("La zona \"%1\" tiene un tipo inválido o duplicado.").arg(zoneFileName);
            return false;
        }
        seenZoneTypes[expectedIndex] = true;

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
        zoneData.type = zoneType;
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

            MapScene* scene = new MapScene(sceneParent);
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

    if (seenZoneTypes.contains(false)) {
        cleanupLoadedZones(loadedZones);
        errorMessage = "El mapa no contiene todas las zonas esperadas por el editor.";
        return false;
    }

    outData.mapName = mapObject.value("name").toString("Mapa sin nombre");
    outData.mapDirectory = mapDirectory.absolutePath();
    outData.zones = loadedZones;
    outData.unresolvedTileCount = unresolvedTileCount;
    return true;
}
