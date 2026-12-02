#ifndef EDITOR_PATHS_H
#define EDITOR_PATHS_H

#include <QDir>
#include <QString>

namespace EditorPaths {
// Folder that holds assets/ and common/tilesets.json
QDir projectRoot();
// Folder where the game reads maps from
QString mapsDirectory();
}  // namespace EditorPaths

#endif  // EDITOR_PATHS_H
