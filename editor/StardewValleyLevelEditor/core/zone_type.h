#ifndef ZONE_TYPE_H
#define ZONE_TYPE_H

#include <QString>
#include <algorithm>
#include <array>
#include <optional>

// Zones that make up a map
// The numeric values are for writing them on the map files
enum class ZoneType : int { Farm = 0, House = 1, Village = 2, Dungeon = 3, CommunityCenter = 4 };

struct ZoneInfo {
    ZoneType type;
    const char* displayName;
    const char* fileName;  // File where the zone is saved (inside the map folder)
};

// HERE DEFINE DEFAULT FILENAMES BY ZONE TYPE
inline constexpr std::array<ZoneInfo, 5> ALL_ZONES = {{
        {ZoneType::Farm, "Granja", "farm.json"},
        {ZoneType::House, "Casa", "house.json"},
        {ZoneType::Village, "Pueblo", "village.json"},
        {ZoneType::Dungeon, "Mazmorra", "dungeon.json"},
        {ZoneType::CommunityCenter, "Centro comunitario", "community_center.json"},
}};

constexpr int toInt(ZoneType type) { return static_cast<int>(type); }

// Returns the zone with the given numeric value, or nullopt if no zone uses it (shouldn't happen
// right?)
constexpr std::optional<ZoneType> zoneTypeFromInt(int rawInt) {
    const auto it =
            std::find_if(ALL_ZONES.begin(), ALL_ZONES.end(),
                         [rawInt](const ZoneInfo& info) { return toInt(info.type) == rawInt; });
    // ALL_ZONES iterator reached the end, no correlated numeric value zone
    if (it == ALL_ZONES.end()) {
        return std::nullopt;
    }
    return it->type;
}

constexpr const ZoneInfo& zoneInfo(ZoneType type) {
    const auto it = std::find_if(ALL_ZONES.begin(), ALL_ZONES.end(),
                                 [type](const ZoneInfo& info) { return info.type == type; });
    return *it;
}

// Name of a subzone shown to the user
inline QString subZoneDisplayName(ZoneType type, int subZoneId) {
    return QString("%1 - Subzona %2").arg(zoneInfo(type).displayName).arg(subZoneId);
}

#endif  // ZONE_TYPE_H
