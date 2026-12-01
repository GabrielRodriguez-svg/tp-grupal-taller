#ifndef MAP_VALIDATOR_H
#define MAP_VALIDATOR_H

#include <QString>
#include <QStringList>

#include "core/zone_type.h"

class AssetLibrary;
class MapDocument;

// Checks that a map has everything the game needs to use it.
// One private check looks at one rule and adds a message for the user for every problem it finds
class MapValidator {
public:
    // Returns every problem found, as text for the user (empty if the map is valid)
    static QStringList validateMap(const MapDocument& document, const AssetLibrary& assets);

private:
    MapValidator(const MapDocument& document, const AssetLibrary& assets);

    void checkZonesHaveSubZones();     // Every zone has at least one subzone
    void checkDungeonLevels();         // The dungeon has 10 subzones (10 levels)
    void checkSubZonesHaveEntrance();  // Every subzone is reached by a trigger from another one.
                                       // Not sure if this one's necesssary
    void checkFarmHasCabin();          // The farm has a cabin prefab
    void checkHouseHasBed();           // The house has a bed prefab
    void checkTriggerBounces();        // No trigger leads onto the start of another one
    void checkTriggersOnSolidCells();  // Neither end of a trigger is a blocking cell

    // Some subzone of `zone` has a prefab whose id starts with `idPrefix`
    bool hasPrefab(ZoneType zone, const QString& idPrefix) const;

    const MapDocument& m_document;
    const AssetLibrary& m_assets;
    QStringList m_errors;
};

#endif  // MAP_VALIDATOR_H
