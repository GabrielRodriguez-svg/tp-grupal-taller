#include "io/tileset_manifest.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QPixmap>
#include <QSet>

#include "core/editor_config.h"

namespace {
bool hasProjectAssets(const QDir& dir) {
    return dir.exists("assets") && dir.exists(EditorConfig::TILESETS_MANIFEST_PATH);
}

QDir resolveProjectRoot() {
    const QStringList startPaths = {QCoreApplication::applicationDirPath(), QDir::currentPath()};
    for (const QString& startPath: startPaths) {
        if (startPath.isEmpty()) {
            continue;
        }
        QDir dir(startPath);
        while (true) {
            if (hasProjectAssets(dir)) {
                return dir;
            }
            if (!dir.cdUp()) {
                break;
            }
        }
    }

#ifdef PROJECT_ROOT_DIR
    const QDir compileTimeRoot(QString::fromUtf8(PROJECT_ROOT_DIR));
    if (hasProjectAssets(compileTimeRoot)) {
        return compileTimeRoot;
    }
#endif

    return QDir();
}

bool readInteger(const QJsonObject& object, const QString& key, int& value) {
    const QJsonValue jsonValue = object.value(key);
    if (!jsonValue.isDouble()) {
        return false;
    }

    value = jsonValue.toInt(-1);
    return value >= 0;
}

bool readPrefab(const QJsonValue& value, int tilesetColumns, int tilesetRows,
                PrefabDefinition& prefab, QString& errorMessage) {
    if (!value.isObject()) {
        errorMessage = "Una entrada de prefab no es un objeto.";
        return false;
    }

    const QJsonObject object = value.toObject();
    const QJsonObject sourceTile = object.value("sourceTile").toObject();
    const QJsonObject sizeTiles = object.value("sizeTiles").toObject();
    prefab.id = object.value("id").toString();
    prefab.name = object.value("name").toString();
    if (prefab.id.isEmpty() || prefab.name.isEmpty() ||
        !readInteger(sourceTile, "x", prefab.sourceX) ||
        !readInteger(sourceTile, "y", prefab.sourceY) ||
        !readInteger(sizeTiles, "width", prefab.widthTiles) ||
        !readInteger(sizeTiles, "height", prefab.heightTiles) || prefab.widthTiles == 0 ||
        prefab.heightTiles == 0 || prefab.sourceX + prefab.widthTiles > tilesetColumns ||
        prefab.sourceY + prefab.heightTiles > tilesetRows) {
        errorMessage = "Un prefab tiene dimensiones inválidas o se sale de su tileset.";
        return false;
    }

    return true;
}
}  // namespace

bool TilesetManifest::load(CategoryMap& categories, QString& errorMessage) {
    const QDir projectRoot = resolveProjectRoot();
    const QString manifestPath =
            projectRoot.exists(EditorConfig::TILESETS_MANIFEST_PATH) ?
                    projectRoot.filePath(EditorConfig::TILESETS_MANIFEST_PATH) :
                    QString(":/") + EditorConfig::TILESETS_MANIFEST_PATH;

    QFile manifest(manifestPath);
    if (!manifest.open(QIODevice::ReadOnly)) {
        errorMessage = QString("No se pudo abrir el manifiesto de tilesets: %1")
                               .arg(manifest.errorString());
        return false;
    }

    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(manifest.readAll(), &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
        errorMessage = QString("El manifiesto de tilesets no es un JSON válido: %1")
                               .arg(parseError.errorString());
        return false;
    }

    const QJsonObject root = document.object();
    if (root.value("schemaVersion").toInt(-1) != 1 || root.value("tilesets").toArray().isEmpty()) {
        errorMessage =
                "El manifiesto de tilesets tiene una versión no soportada o no tiene tilesets.";
        return false;
    }

    CategoryMap loadedCatalog;
    QSet<QString> tilesetIds;
    const QJsonArray tilesets = root.value("tilesets").toArray();
    for (const QJsonValue& tilesetValue: tilesets) {
        if (!tilesetValue.isObject()) {
            errorMessage = "Una entrada de tileset no es un objeto.";
            return false;
        }

        const QJsonObject object = tilesetValue.toObject();
        const QString id = object.value("id").toString();
        const QString type = object.value("type").toString();
        const QString name = object.value("displayName").toString();
        const QString editorCategory = object.value("editorCategory").toString();
        const QString image = object.value("image").toString();
        int editorDisplayRow = -1;
        int tileSize = -1;
        int columns = -1;
        int rows = -1;
        if (id.isEmpty() || type.isEmpty() || name.isEmpty() || editorCategory.isEmpty() ||
            image.isEmpty() || tilesetIds.contains(id) ||
            !readInteger(object, "editorDisplayRow", editorDisplayRow) ||
            !readInteger(object, "tileSize", tileSize) ||
            !readInteger(object, "columns", columns) || !readInteger(object, "rows", rows) ||
            tileSize == 0 || columns == 0 || rows == 0 || !object.value("prefabs").isArray()) {
            errorMessage = "Una entrada de tileset tiene campos faltantes o valores inválidos.";
            return false;
        }

        const QString diskImagePath =
                projectRoot.exists() ? projectRoot.filePath(image) : QString();
        const QString imagePath = QFileInfo::exists(diskImagePath) ? diskImagePath : image;
        const QPixmap spritesheetImage(imagePath);
        if (spritesheetImage.isNull() || spritesheetImage.width() != columns * tileSize ||
            spritesheetImage.height() != rows * tileSize) {
            errorMessage =
                    QString("La imagen o las dimensiones del tileset \"%1\" son inválidas (%2).")
                            .arg(id, imagePath);
            return false;
        }

        TilesetDefinition definition;
        definition.id = id;
        definition.type = type;
        definition.name = name;
        definition.imagePath = imagePath;
        definition.image = spritesheetImage;
        definition.tileSize = tileSize;
        definition.columns = columns;
        definition.rows = rows;

        const QJsonArray prefabs = object.value("prefabs").toArray();
        for (const QJsonValue& prefabValue: prefabs) {
            PrefabDefinition prefab;
            if (!readPrefab(prefabValue, columns, rows, prefab, errorMessage)) {
                errorMessage = QString("Tileset \"%1\": %2").arg(id, errorMessage);
                return false;
            }
            definition.prefabs.append(prefab);
        }

        QList<TilesetRow>& categoryRows = loadedCatalog[editorCategory];
        while (categoryRows.size() <= editorDisplayRow) {
            categoryRows.append(TilesetRow{});
        }
        categoryRows[editorDisplayRow].append(definition);
        tilesetIds.insert(id);
    }

    categories = loadedCatalog;
    errorMessage.clear();
    return true;
}
