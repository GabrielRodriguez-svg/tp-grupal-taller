#include "core/editor_paths.h"

#include <QCoreApplication>
#include <QStringList>

#include "core/editor_config.h"

namespace {
bool hasProjectAssets(const QDir& dir) {
    return dir.exists("assets") && dir.exists(EditorConfig::TILESETS_MANIFEST_PATH);
}
}  // namespace

QDir EditorPaths::projectRoot() {
#ifdef TALLER_DATA_DIR
    // Built from the root CMake: ~/.local/share/NAME (WHEN INSTALLED)
    const QDir dataDir(QString::fromUtf8(TALLER_DATA_DIR));
    if (hasProjectAssets(dataDir)) {
        return dataDir;
    }
#endif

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

QString EditorPaths::mapsDirectory() {
    const QDir root = projectRoot();
    if (root.exists("maps")) {
        return root.filePath("maps");
    }
    return QDir::currentPath();
}
