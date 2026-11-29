#include "catalog/asset_catalog.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QHash>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QPixmap>
#include <QSet>

#include "core/editor_config.h"
#include "core/tile_ref.h"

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
        errorMessage = "A prefab entry is not an object.";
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
        errorMessage = "A prefab has invalid dimensions or is outside its tileset.";
        return false;
    }

    return true;
}
}  // namespace

bool AssetCatalog::loadDefault(CategoryMap& catalog, QString& errorMessage) {
    const QDir projectRoot = resolveProjectRoot();
    const QString manifestPath =
            projectRoot.exists(EditorConfig::TILESETS_MANIFEST_PATH) ?
                    projectRoot.filePath(EditorConfig::TILESETS_MANIFEST_PATH) :
                    QString(":/") + EditorConfig::TILESETS_MANIFEST_PATH;

    QFile manifest(manifestPath);
    if (!manifest.open(QIODevice::ReadOnly)) {
        errorMessage =
                QString("Could not open the tileset manifest: %1").arg(manifest.errorString());
        return false;
    }

    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(manifest.readAll(), &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
        errorMessage =
                QString("The tileset manifest is invalid JSON: %1").arg(parseError.errorString());
        return false;
    }

    const QJsonObject root = document.object();
    if (root.value("schemaVersion").toInt(-1) != 1 || root.value("tilesets").toArray().isEmpty()) {
        errorMessage = "The tileset manifest has an unsupported version or no tilesets.";
        return false;
    }

    CategoryMap loadedCatalog;
    QSet<QString> tilesetIds;
    const QJsonArray tilesets = root.value("tilesets").toArray();
    for (const QJsonValue& tilesetValue: tilesets) {
        if (!tilesetValue.isObject()) {
            errorMessage = "A tileset entry is not an object.";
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
            errorMessage = "A tileset entry is missing required fields or has invalid values.";
            return false;
        }

        const QString diskImagePath =
                projectRoot.exists() ? projectRoot.filePath(image) : QString();
        const QString imagePath = QFileInfo::exists(diskImagePath) ? diskImagePath : image;
        const QPixmap spritesheetImage(imagePath);
        if (spritesheetImage.isNull() || spritesheetImage.width() != columns * tileSize ||
            spritesheetImage.height() != rows * tileSize) {
            errorMessage = QString("The image or dimensions for tileset \"%1\" are invalid (%2).")
                                   .arg(id, imagePath);
            return false;
        }

        TilesetDefinition definition;
        definition.id = id;
        definition.type = type;
        definition.name = name;
        definition.imagePath = imagePath;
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

    catalog = loadedCatalog;
    errorMessage.clear();
    return true;
}

QHash<QString, QPixmap> AssetCatalog::buildTileImageLookup(const CategoryMap& catalog) {
    QHash<QString, QPixmap> tileImages;

    for (const QList<TilesetRow>& rows: catalog) {
        for (const TilesetRow& row: rows) {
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

QHash<QString, PrefabDefinition> AssetCatalog::buildPrefabLookup(const CategoryMap& catalog) {
    QHash<QString, PrefabDefinition> prefabs;

    for (const QList<TilesetRow>& rows: catalog) {
        for (const TilesetRow& row: rows) {
            for (const TilesetDefinition& definition: row) {
                for (const PrefabDefinition& prefab: definition.prefabs) {
                    prefabs.insert(prefabKey(definition.id, prefab.id), prefab);
                }
            }
        }
    }

    return prefabs;
}
