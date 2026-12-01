#include "saved_game.h"

#include <algorithm>
#include <stdexcept>

#include <nlohmann/json.hpp>

using json = nlohmann::json;

namespace {

json slot_to_json(const SavedSlot& slot) {
    return json{{"index", slot.index},
                {"item_type", slot.item_type},
                {"subtype", slot.subtype},
                {"quality", slot.quality},
                {"amount", slot.amount}};
}

SavedSlot slot_from_json(const json& j) {
    return SavedSlot{j.at("index").get<uint8_t>(), j.at("item_type").get<uint8_t>(),
                     j.at("subtype").get<uint8_t>(), j.at("quality").get<uint8_t>(),
                     j.at("amount").get<uint8_t>()};
}

json player_to_json(const SavedPlayer& p) {
    json slots = json::array();
    std::transform(p.slots.begin(), p.slots.end(), std::back_inserter(slots),
                   [](const auto& slot) { return slot_to_json(slot); });
    return json{{"name", p.name},
                {"accessory", p.accessory},
                {"hat", p.hat},
                {"hair", p.hair},
                {"hair_r", p.hair_r},
                {"hair_g", p.hair_g},
                {"hair_b", p.hair_b},
                {"shirt", p.shirt},
                {"pants", p.pants},
                {"pants_r", p.pants_r},
                {"pants_g", p.pants_g},
                {"pants_b", p.pants_b},
                {"coins", p.coins},
                {"life", p.life},
                {"max_life", p.max_life},
                {"energy", p.energy},
                {"max_energy", p.max_energy},
                {"zone", p.zone},
                {"subzone", p.subzone},
                {"x", p.x},
                {"y", p.y},
                {"slots", slots}};
}

SavedPlayer player_from_json(const json& j) {
    SavedPlayer p;
    p.name = j.at("name").get<std::string>();
    p.accessory = j.at("accessory").get<uint8_t>();
    p.hat = j.at("hat").get<uint8_t>();
    p.hair = j.at("hair").get<uint8_t>();
    p.hair_r = j.at("hair_r").get<uint8_t>();
    p.hair_g = j.at("hair_g").get<uint8_t>();
    p.hair_b = j.at("hair_b").get<uint8_t>();
    p.shirt = j.at("shirt").get<uint8_t>();
    p.pants = j.at("pants").get<uint8_t>();
    p.pants_r = j.at("pants_r").get<uint8_t>();
    p.pants_g = j.at("pants_g").get<uint8_t>();
    p.pants_b = j.at("pants_b").get<uint8_t>();
    p.coins = j.at("coins").get<uint32_t>();
    p.life = j.at("life").get<uint16_t>();
    p.max_life = j.at("max_life").get<uint16_t>();
    p.energy = j.at("energy").get<uint16_t>();
    p.max_energy = j.at("max_energy").get<uint16_t>();
    p.zone = j.at("zone").get<uint8_t>();
    p.subzone = j.at("subzone").get<uint8_t>();
    p.x = j.at("x").get<float>();
    p.y = j.at("y").get<float>();
    std::transform(j.at("slots").begin(), j.at("slots").end(), std::back_inserter(p.slots),
                   [](const auto& slot) { return slot_from_json(slot); });
    return p;
}

json donations_to_json(const std::vector<SavedDonation>& donations) {
    json list = json::array();
    std::transform(donations.begin(), donations.end(), std::back_inserter(list),
                   [](const SavedDonation& donation) {
                       return json{{"subtype", donation.subtype}, {"amount", donation.amount}};
                   });
    return list;
}

std::vector<SavedDonation> donations_from_json(const json& list) {
    std::vector<SavedDonation> donations;
    std::transform(list.begin(), list.end(), std::back_inserter(donations), [](const json& entry) {
        return SavedDonation{entry.at("subtype").get<uint8_t>(),
                             entry.at("amount").get<uint16_t>()};
    });
    return donations;
}

json center_to_json(const SavedCenter& center) {
    return {{"completed_sets", center.completed_sets},
            {"crops", donations_to_json(center.crops)},
            {"metals", donations_to_json(center.metals)},
            {"animal_products", donations_to_json(center.animal_products)},
            {"skeleton_rooms", center.skeleton_rooms},
            {"donated_coins", center.donated_coins}};
}

SavedCenter center_from_json(const json& j) {
    SavedCenter center;
    center.completed_sets = j.at("completed_sets").get<std::vector<uint8_t>>();
    center.crops = donations_from_json(j.at("crops"));
    center.metals = donations_from_json(j.at("metals"));
    center.animal_products = donations_from_json(j.at("animal_products"));
    center.skeleton_rooms = j.at("skeleton_rooms").get<std::vector<uint8_t>>();
    center.donated_coins = j.at("donated_coins").get<uint32_t>();
    return center;
}

}  // namespace


std::string saved_game_to_json(const SavedGame& game) {
    json players = json::array();
    std::transform(game.players.begin(), game.players.end(), std::back_inserter(players),
                   [](const auto& player) { return player_to_json(player); });
    json j{{"name", game.name},
           {"creator", game.creator},
           {"map_id", game.map_id},
           {"day", game.day},
           {"code", game.code},
           {"players", players},
           {"center", center_to_json(game.center)},
           {"money_set_reward_active", game.money_set_reward_active}};
    return j.dump(2);
}

SavedGame saved_game_from_json(const std::string& text) {
    try {
        auto j = json::parse(text);
        SavedGame game;
        game.name = j.at("name").get<std::string>();
        game.creator = j.at("creator").get<std::string>();
        game.map_id = j.at("map_id").get<uint32_t>();
        game.day = j.at("day").get<uint16_t>();
        game.code = j.at("code").get<std::string>();
        game.money_set_reward_active = j.value("money_set_reward_active", false);
        game.center = center_from_json(j.at("center"));
        for (const auto& player: j.at("players")) {
            game.players.push_back(player_from_json(player));
        }
        return game;
    } catch (const json::exception& error) {
        throw std::runtime_error(std::string("partida guardada inválida: ") + error.what());
    }
}
