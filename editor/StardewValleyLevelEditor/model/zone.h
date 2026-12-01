#ifndef ZONE_H
#define ZONE_H

#include <QSize>
#include <memory>
#include <vector>

#include "core/zone_type.h"
#include "model/sub_zone.h"

// One zone of the map (farm, dungeon...) and its subzones.
// Subzones are always numbered 0..N-1 in order (Removing one, renumbers the ones after it) this way
// the number the user sees while editing is the same one saved to (and loaded from) the map file.
class Zone {
public:
    explicit Zone(ZoneType type);

    ZoneType type() const;

    // Creates a subzone at the end, with id = number of subzones it had before
    SubZone& addSubZone(QSize size);
    // Removes the subzone and moves the ids of the following ones down by one (Returns false if no
    // subzone with specified id)
    // DON'T CALL IT ALONE, triggers must be deleted along the respective subzone
    bool removeSubZone(int id);

    SubZone* findSubZone(int id);
    const SubZone* findSubZone(int id) const;
    const std::vector<std::unique_ptr<SubZone>>& subZones() const;

private:
    ZoneType m_type;
    std::vector<std::unique_ptr<SubZone>> m_subZones;
};

#endif  // ZONE_H
