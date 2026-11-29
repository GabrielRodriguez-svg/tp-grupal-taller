#include "io/map_serializer.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QJsonValue>
#include <QSaveFile>
#include <QSet>
#include <QSize>
#include <memory>
#include <optional>
#include <utility>

#include "core/editor_config.h"
#include "io/sub_zone_json.h"
#include "model/sub_zone.h"
#include "model/zone.h"
#include "tools/trigger_manager.h"

namespace {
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

QJsonObject zoneToJson(const Zone& zone, const TriggerManager& triggerManager) {
    QJsonObject zoneObject;
    zoneObject["format_version"] = 3;
    zoneObject["type"] = toInt(zone.type());
    zoneObject["width"] = EditorConfig::MAP_WIDTH;
    zoneObject["height"] = EditorConfig::MAP_HEIGHT;

    QJsonArray subZonesArray;
    for (const std::unique_ptr<SubZone>& subZone: zone.subZones()) {
        QJsonObject subZoneObject = SubZoneJson::toJson(*subZone);
        subZoneObject["triggers"] = triggerManager.triggersForSubZone(zone.type(), subZone->id());
        subZonesArray.append(subZoneObject);
    }
    zoneObject["subzones"] = subZonesArray;
    return zoneObject;
}

// Reads one zone file into its zone of `document`. Its triggers are appended to `outTriggers`
bool loadZone(const QString& zoneFilePath, const QString& zoneFileName,
              const QHash<QString, PrefabDefinition>& prefabs, QSet<int>& seenZoneTypes,
              MapDocument& document, QVector<LoadedSubZoneTriggers>& outTriggers,
              QString& errorMessage) {
    QJsonObject zoneObject;
    if (!readJsonObject(zoneFilePath, zoneObject, errorMessage)) {
        return false;
    }

    const int formatVersion = zoneObject.value("format_version").toInt(-1);
    const std::optional<ZoneType> zoneType = zoneTypeFromInt(zoneObject.value("type").toInt(-1));
    const int width = zoneObject.value("width").toInt(-1);
    const int height = zoneObject.value("height").toInt(-1);

    if (formatVersion != 3) {
        errorMessage = QString("La zona \"%1\" debe tener format_version 3.").arg(zoneFileName);
        return false;
    }

    if (!zoneType || seenZoneTypes.contains(toInt(*zoneType))) {
        errorMessage =
                QString("La zona \"%1\" tiene un tipo inválido o duplicado.").arg(zoneFileName);
        return false;
    }
    seenZoneTypes.insert(toInt(*zoneType));

    if (width < 1 || width > EditorConfig::MAP_WIDTH || height < 1 ||
        height > EditorConfig::MAP_HEIGHT) {
        errorMessage = QString("Las dimensiones de \"%1\" no son compatibles con el editor.")
                               .arg(zoneFileName);
        return false;
    }

    // A zone without subzones can't be seen nor edited, so it is never saved nor accepted
    const QJsonArray subZonesArray = zoneObject.value("subzones").toArray();
    if (subZonesArray.isEmpty()) {
        errorMessage = QString("La zona \"%1\" no contiene subzonas.").arg(zoneFileName);
        return false;
    }

    Zone& zone = document.zone(*zoneType);
    for (const QJsonValue& subZoneValue: subZonesArray) {
        if (!subZoneValue.isObject()) {
            errorMessage =
                    QString("Una subzona de \"%1\" tiene formato inválido.").arg(zoneFileName);
            return false;
        }

        const QJsonObject subZoneObject = subZoneValue.toObject();
        const int expectedId = static_cast<int>(zone.subZones().size()) + 1;
        if (subZoneObject.value("subzone").toInt(-1) != expectedId) {
            errorMessage = QString("Las subzonas de \"%1\" deben tener IDs consecutivos desde 1.")
                                   .arg(zoneFileName);
            return false;
        }

        // Ids have to be consecutive from 1, so the new subzone gets this same id
        SubZone& subZone = zone.addSubZone(EditorConfig::MAP_SIZE);
        if (!SubZoneJson::fromJson(subZoneObject, QSize(width, height), prefabs, subZone,
                                   errorMessage)) {
            return false;
        }

        outTriggers.append({*zoneType, subZone.id(), subZoneObject.value("triggers").toArray()});
    }
    return true;
}
}  // namespace

bool MapSerializer::saveMap(const QString& outputDirectory, const MapDocument& document,
                            const TriggerManager& triggerManager, QString& errorMessage) {
    QDir directory(outputDirectory);
    if (!directory.exists() && !directory.mkpath(".")) {
        errorMessage = "No se pudo crear la carpeta de destino.";
        return false;
    }

    QJsonArray zonesArray;
    for (const ZoneInfo& info: ALL_ZONES) {
        const Zone& zone = document.zone(info.type);
        // A zone without subzones can't be seen nor edited, so it isn't part of the map
        if (zone.subZones().empty()) {
            continue;
        }

        const QJsonObject zoneObject = zoneToJson(zone, triggerManager);
        if (!writeJsonFile(directory.filePath(info.fileName), QJsonDocument(zoneObject),
                           errorMessage)) {
            errorMessage =
                    QString("No se pudo guardar \"%1\": %2").arg(info.fileName, errorMessage);
            return false;
        }

        QJsonObject zoneReference;
        zoneReference["file"] = info.fileName;
        zonesArray.append(zoneReference);
    }

    QJsonObject mapObject;
    mapObject["format_version"] = 2;
    mapObject["id"] = 0;
    mapObject["name"] = document.name();
    mapObject["zones"] = zonesArray;

    if (!writeJsonFile(directory.filePath("map.json"), QJsonDocument(mapObject), errorMessage)) {
        errorMessage = QString("No se pudo guardar map.json: %1").arg(errorMessage);
        return false;
    }

    return true;
}

bool MapSerializer::loadMap(const QString& mapFilePath,
                            const QHash<QString, PrefabDefinition>& prefabs, LoadedMapData& outData,
                            QString& errorMessage) {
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

    const QDir mapDirectory = QFileInfo(mapFilePath).absoluteDir();

    // Everything is read into local data, so if anything fails `outData` is left untouched
    MapDocument document;
    QVector<LoadedSubZoneTriggers> triggers;
    QSet<int> seenZoneTypes;

    for (const QJsonValue& zoneRefValue: zonesArray) {
        if (!zoneRefValue.isObject()) {
            errorMessage = "Una entrada de zona en map.json tiene formato inválido.";
            return false;
        }

        const QString zoneFileName = zoneRefValue.toObject().value("file").toString();
        if (zoneFileName.isEmpty()) {
            errorMessage = "Falta el campo \"file\" en una zona de map.json.";
            return false;
        }

        if (!loadZone(mapDirectory.filePath(zoneFileName), zoneFileName, prefabs, seenZoneTypes,
                      document, triggers, errorMessage)) {
            return false;
        }
    }

    // Placeholder for now as defined by the professor the zone house shouldn't be editable in the
    // editor if (seenZoneTypes.size() != static_cast<qsizetype>(ALL_ZONES.size())) {
    //     errorMessage = "El mapa no contiene todas las zonas esperadas por el editor.";
    //     return false;
    // }

    document.setName(mapObject.value("name").toString("Mapa sin nombre"));
    outData.document = std::move(document);
    outData.mapDirectory = mapDirectory.absolutePath();
    outData.triggers = std::move(triggers);
    return true;
}
