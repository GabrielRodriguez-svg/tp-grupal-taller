#include "io/map_serializer.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QJsonValue>
#include <QPoint>
#include <QSaveFile>
#include <QSet>
#include <QSize>
#include <QVector>
#include <memory>
#include <optional>
#include <utility>

#include "core/editor_config.h"
#include "io/sub_zone_json.h"
#include "model/sub_zone.h"
#include "model/trigger.h"
#include "model/zone.h"

namespace {
// Version of the zone files this editor writes and reads
constexpr int ZONE_FORMAT_VERSION = 5;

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

QJsonObject locationToJson(const MapLocation& location) {
    QJsonObject object;
    object["type"] = toInt(location.zone);
    object["subzone"] = location.subZoneId;
    object["x"] = location.tile.x();
    object["y"] = location.tile.y();
    return object;
}

// Triggers are saved inside the subzone they start from: {x, y, to{type, subzone, x, y}}
QJsonArray triggersFromSubZone(const MapDocument& document, ZoneType zone, int subZoneId) {
    QJsonArray triggersArray;
    for (const Trigger& trigger: document.triggers()) {
        if (trigger.from.zone != zone || trigger.from.subZoneId != subZoneId) {
            continue;
        }
        QJsonObject triggerObject;
        triggerObject["x"] = trigger.from.tile.x();
        triggerObject["y"] = trigger.from.tile.y();
        triggerObject["to"] = locationToJson(trigger.to);
        triggersArray.append(triggerObject);
    }
    return triggersArray;
}

// Reads the "triggers" of one subzone (Only their format)
bool readSubZoneTriggers(const QJsonObject& subZoneObject, const MapLocation& subZone,
                         QSize dataSize, QVector<Trigger>& outTriggers, QString& errorMessage) {
    const QJsonValue triggersValue = subZoneObject.value("triggers");
    if (!triggersValue.isUndefined() && !triggersValue.isArray()) {
        errorMessage = "El campo triggers de la subzona debe ser un arreglo.";
        return false;
    }

    for (const QJsonValue& triggerValue: triggersValue.toArray()) {
        const QJsonObject triggerObject = triggerValue.toObject();
        const QJsonObject target = triggerObject.value("to").toObject();
        const std::optional<ZoneType> targetZone = zoneTypeFromInt(target.value("type").toInt(-1));
        const QPoint tile(triggerObject.value("x").toInt(-1), triggerObject.value("y").toInt(-1));
        if (!triggerValue.isObject() || !targetZone || tile.x() < 0 || tile.y() < 0 ||
            tile.x() >= dataSize.width() || tile.y() >= dataSize.height()) {
            errorMessage = "Un trigger de la subzona tiene un formato o una posición inválidos.";
            return false;
        }

        outTriggers.append(Trigger{
                MapLocation{subZone.zone, subZone.subZoneId, tile},
                MapLocation{*targetZone, target.value("subzone").toInt(-1),
                            QPoint(target.value("x").toInt(-1), target.value("y").toInt(-1))}});
    }
    return true;
}

QJsonObject zoneToJson(const MapDocument& document, const Zone& zone, const AssetLibrary& assets) {
    QJsonObject zoneObject;
    zoneObject["format_version"] = ZONE_FORMAT_VERSION;
    zoneObject["type"] = toInt(zone.type());

    QJsonArray subZonesArray;
    for (const std::unique_ptr<SubZone>& subZone: zone.subZones()) {
        QJsonObject subZoneObject = SubZoneJson::toJson(*subZone, assets);
        subZoneObject["width"] = subZone->size().width();
        subZoneObject["height"] = subZone->size().height();
        subZoneObject["triggers"] = triggersFromSubZone(document, zone.type(), subZone->id());
        subZonesArray.append(subZoneObject);
    }
    zoneObject["subzones"] = subZonesArray;
    return zoneObject;
}

// Reads one zone file into its zone of `document`. Its triggers are appended to `outTriggers`
bool loadZone(const QString& zoneFilePath, const QString& zoneFileName, const AssetLibrary& assets,
              QSet<int>& seenZoneTypes, MapDocument& document, QVector<Trigger>& outTriggers,
              QString& errorMessage) {
    QJsonObject zoneObject;
    if (!readJsonObject(zoneFilePath, zoneObject, errorMessage)) {
        return false;
    }

    const int formatVersion = zoneObject.value("format_version").toInt(-1);
    const std::optional<ZoneType> zoneType = zoneTypeFromInt(zoneObject.value("type").toInt(-1));

    if (formatVersion != ZONE_FORMAT_VERSION) {
        errorMessage = QString("La zona \"%1\" debe tener format_version %2.")
                               .arg(zoneFileName)
                               .arg(ZONE_FORMAT_VERSION);
        return false;
    }

    if (!zoneType || seenZoneTypes.contains(toInt(*zoneType))) {
        errorMessage =
                QString("La zona \"%1\" tiene un tipo inválido o duplicado.").arg(zoneFileName);
        return false;
    }
    seenZoneTypes.insert(toInt(*zoneType));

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

        const QSize size(subZoneObject.value("width").toInt(-1),
                         subZoneObject.value("height").toInt(-1));
        if (!EditorConfig::isValidSubZoneSize(size)) {
            errorMessage = QString("La subzona %1 de \"%2\" tiene dimensiones inválidas (de %3 a "
                                   "%4 tiles por lado).")
                                   .arg(expectedId)
                                   .arg(zoneFileName)
                                   .arg(EditorConfig::MIN_SUBZONE_SIDE)
                                   .arg(EditorConfig::MAX_SUBZONE_SIDE);
            return false;
        }

        // Ids have to be consecutive from 1, so the new subzone gets this same id
        SubZone& subZone = zone.addSubZone(size);
        if (!SubZoneJson::fromJson(subZoneObject, size, assets, subZone, errorMessage) ||
            !readSubZoneTriggers(subZoneObject, MapLocation{*zoneType, subZone.id(), QPoint()},
                                 size, outTriggers, errorMessage)) {
            return false;
        }
    }
    return true;
}

}  // namespace

bool MapSerializer::saveMap(const QString& outputDirectory, const MapDocument& document,
                            const AssetLibrary& assets, QString& errorMessage) {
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

        const QJsonObject zoneObject = zoneToJson(document, zone, assets);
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

bool MapSerializer::loadMap(const QString& mapFilePath, const AssetLibrary& assets,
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

    const QDir mapDirectory = QFileInfo(mapFilePath).absoluteDir();

    // Everything is read into local data, so if anything fails `outData` is left untouched
    MapDocument document;
    QVector<Trigger> triggers;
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

        if (!loadZone(mapDirectory.filePath(zoneFileName), zoneFileName, assets, seenZoneTypes,
                      document, triggers, errorMessage)) {
            return false;
        }
    }

    // Triggers can lead to any zone, so they are added once every zone was read
    for (const Trigger& trigger: triggers) {
        if (!document.addTrigger(trigger)) {
            errorMessage = QString("Un trigger de \"%1\" (subzona %2) repite su tile de origen o "
                                   "lleva a una subzona o a un tile que no existe.")
                                   .arg(zoneInfo(trigger.from.zone).fileName)
                                   .arg(trigger.from.subZoneId);
            return false;
        }
    }

    document.setName(mapObject.value("name").toString("Mapa sin nombre"));
    outData.document = std::move(document);
    outData.mapDirectory = mapDirectory.absolutePath();
    return true;
}
