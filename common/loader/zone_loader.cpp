#include "zone_loader.h"

ZoneLoader::ZoneLoader(JsonManager& manager, Printer& printer):
        manager(manager), printer(printer) {}


std::vector<Tile> ZoneLoader::obtain_tiles(const json& j) {
    std::vector<Tile> tiles{};

    for (const auto& row: j.at(tiles_json_key)) {
        for (const auto& tile: row) {
            const auto& tile_type = static_cast<TileType>(tile);
            tiles.emplace_back(Tile(tile_type));
        }
    }

    return tiles;
}

std::map<Position, TriggerTarget> ZoneLoader::obtain_triggers(const json& j) {
    std::map<Position, TriggerTarget> triggers{};

    for (const auto& trigger_json: j.at(triggers_json_key)) {
        const auto& x = static_cast<uint32_t>(trigger_json.at(x_json_key));
        const auto& y = static_cast<uint32_t>(trigger_json.at(y_json_key));

        const auto& to_json = trigger_json.at(to_json_key);
        const auto& zone_target = static_cast<ZoneType>(to_json.at(type_json_key));
        const auto& subzone_target = static_cast<SubzoneID>(to_json.at(subzone_json_key));
        const auto& x_target = static_cast<uint32_t>(to_json.at(x_json_key));
        const auto& y_target = static_cast<uint32_t>(to_json.at(y_json_key));

        triggers.insert_or_assign(Position(x, y),
                                  TriggerTarget(zone_target, subzone_target, x_target, y_target));
    }

    return triggers;
}

std::optional<std::map<LayerType, Layer>> ZoneLoader::obtain_layers(const json& j,
                                                                    const SubzoneID& id_sbz,
                                                                    const ZoneType& zone_type) {
    std::map<LayerType, Layer> layers_map{};

    for (const auto& layer: j.at(layers_json_key)) {
        const auto& lay_type = static_cast<LayerType>(layer.at(type_json_key));
        const auto& res_pair =
                layers_map.emplace(lay_type, Layer(lay_type, std::move(obtain_tiles(layer))));
        if (!res_pair.second) {
            printer.stderr(std::string("Layer duplicated: ") +
                           std::to_string(static_cast<int>(lay_type)) +
                           " at subzone: " + std::to_string(static_cast<int>(id_sbz)) +
                           " in zone: " + std::to_string(static_cast<int>(zone_type)));
            return std::nullopt;
        }
    }

    return layers_map;
}

std::optional<SubZone> ZoneLoader::obtain_subzone(const json& j, const ZoneType& zone_type) {
    const uint8_t subzone = static_cast<SubzoneID>(j.at(subzone_json_key));
    auto&& res_opt = obtain_layers(j, subzone, zone_type);
    if (!res_opt.has_value()) {
        printer.stderr(std::string(
                "Failed to obtain layers in subzone: " + std::to_string(static_cast<int>(subzone)) +
                " at zone: " + std::to_string(static_cast<int>(zone_type))));
        return std::nullopt;
    }

    auto&& triggers = obtain_triggers(j);
    return SubZone(subzone, std::move(res_opt.value()), std::move(triggers));
}

std::optional<Zone> ZoneLoader::load_zone_from_path(const filesystem::path& zone_path) {
    try {
        const auto json_zone = manager.load_json_from_path(zone_path);

        std::map<SubzoneID, SubZone> subzones_for_zone{};

        const auto& id = static_cast<std::string>(json_zone.at(id_json_key));
        const auto& type_zone = static_cast<ZoneType>(json_zone.at(type_json_key));
        const auto& width = static_cast<uint32_t>(json_zone.at(width_json_key));
        const auto& height = static_cast<uint32_t>(json_zone.at(height_json_key));
        const auto& tile_size = static_cast<uint8_t>(json_zone.at(tile_size_json_key));

        for (const auto& subzone_json: json_zone.at(subzones_json_key)) {

            auto&& res_opt = obtain_subzone(subzone_json, type_zone);
            if (res_opt.has_value()) {
                const auto sub_id = res_opt.value().get_id();

                const auto res_par = subzones_for_zone.emplace(res_opt.value().get_id(),
                                                               std::move(res_opt.value()));
                if (!res_par.second) {
                    printer.stderr(
                            std::string("Subzone: ") + std::to_string(static_cast<int>(sub_id)) +
                            " duplicated at zone: " + std::to_string(static_cast<int>(type_zone)));
                    return std::nullopt;
                }

            } else {
                printer.stderr("Failed to obtain a subzone at zone with path: " +
                               zone_path.string());
                return std::nullopt;
            }
        }

        return Zone(type_zone, std::move(subzones_for_zone), width, height);

    } catch (const std::exception& e) {
        printer.stderr(e.what());
        return std::nullopt;
    } catch (...) {
        printer.stderr("An unknown error as ocurred");
        return std::nullopt;
    }
}
