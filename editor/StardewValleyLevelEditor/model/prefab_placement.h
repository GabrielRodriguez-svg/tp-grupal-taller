#ifndef PREFAB_PLACEMENT_H
#define PREFAB_PLACEMENT_H

#include <QRect>
#include <QString>

// A prefab placed on one layer of a subzone. It covers `area` (in tiles)
// Can only be erased all together
struct PrefabPlacement {
    int id = 0;  // Unique inside its subzone. default id is 0, meaning "no placement"
    QString tilesetId;
    QString prefabId;
    int layer = 0;
    QRect area;
};

#endif  // PREFAB_PLACEMENT_H
