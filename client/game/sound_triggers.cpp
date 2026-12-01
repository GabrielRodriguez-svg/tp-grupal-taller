#include "game/sound_triggers.h"

#include <SDL2/SDL.h>

#include "common/protocol/inventory/item_type.h"
#include "common/protocol/inventory/tool_type.h"

namespace {
constexpr uint32_t STEP_INTERVAL_MS = 350;
constexpr uint32_t SETTLE_MS = 2000;
constexpr uint8_t TOOL_ITEM = static_cast<uint8_t>(ItemType::TOOL);
constexpr uint8_t SEED_ITEM = static_cast<uint8_t>(ItemType::SEED);
constexpr uint8_t CROP_ITEM = static_cast<uint8_t>(ItemType::CROP);
constexpr uint8_t PRODUCT_ITEM = static_cast<uint8_t>(ItemType::ANIMAL_PRODUCT);
constexpr uint8_t COW_SUBTYPE = 0;
}  // namespace

SoundTriggers::SoundTriggers(AudioPlayer& audio):
        audio(audio),
        last_track(),
        last_zone(),
        last_state(EntityState::IDLE),
        last_coins(0),
        last_items(0),
        last_produce(0),
        last_seeds(0),
        chest_was_open(false),
        gift_was_pending(false),
        day_was_over(false),
        alternate_step(false),
        next_step_at(0),
        settled_at(SDL_GetTicks() + SETTLE_MS) {}

void SoundTriggers::update(const GameState& state) {
    on_zone(state);
    on_own_state(state);
    on_steps(state);
    on_inventory(state);
    on_coins(state);
    on_windows(state);
}

void SoundTriggers::on_action_denied() { audio.play(Sound::DENIED); }

void SoundTriggers::on_entity_clicked(const GameState& state, EntityID entity) {
    const auto& entities = state.all_entities();
    const auto found = entities.find(entity);
    if (found == entities.end() || found->second.kind != EntityKind::ANIMAL) {
        return;
    }
    audio.play(found->second.sub_type == COW_SUBTYPE ? Sound::COW : Sound::CHICKEN);
}

// private methods

Track SoundTriggers::track_of(ZoneType zone) {
    switch (zone) {
        case ZoneType::FARM:
        case ZoneType::HOUSE:
            return Track::FARM;
        case ZoneType::VILLAGE:
        case ZoneType::COMUNITY_CENTER:
            return Track::VILLAGE;
        case ZoneType::DUNGEON:
            return Track::DUNGEON;
    }
    return Track::FARM;
}

bool SoundTriggers::is_stone(ZoneType zone) {
    return zone == ZoneType::DUNGEON || zone == ZoneType::HOUSE ||
           zone == ZoneType::COMUNITY_CENTER;
}

std::optional<Sound> SoundTriggers::tool_sound(const GameState& state) {
    const Inventory& inventory = state.inventory();
    const ItemInfo item = inventory.slot(inventory.selected_slot()).info;
    if (item.item_type != TOOL_ITEM) {
        return std::nullopt;
    }
    switch (static_cast<ToolType>(item.subtype)) {
        case ToolType::WATERING_CAN:
            return Sound::WATER;
        case ToolType::SHOVEL:
            return Sound::DIG;
        case ToolType::PICKAXE:
            return Sound::PICKAXE;
        case ToolType::SWORD:
            return Sound::SWORD_SWING;
    }
    return std::nullopt;
}

bool SoundTriggers::just_started(bool now, bool& before) {
    const bool started = now && !before;
    before = now;
    return started;
}

bool SoundTriggers::is_settling() const { return SDL_GetTicks() < settled_at; }

Sound SoundTriggers::step_sound(const GameState& state) const {
    const auto& zone = state.zone_type();
    if (zone && is_stone(*zone)) {
        return alternate_step ? Sound::STEP_STONE_2 : Sound::STEP_STONE_1;
    }
    return alternate_step ? Sound::STEP_GRASS_2 : Sound::STEP_GRASS_1;
}

void SoundTriggers::play_for_state(const GameState& state, EntityState now) {
    switch (now) {
        case EntityState::USING_TOOL:
            if (const auto sound = tool_sound(state)) {
                audio.play(*sound);
            }
            break;
        case EntityState::ATTACKING:
            audio.play(Sound::SWORD_SWING);
            break;
        case EntityState::HURT:
            audio.play(Sound::HURT);
            break;
        case EntityState::UNCONSCIOUS:
        case EntityState::DEAD:
            audio.play(Sound::DEATH);
            break;
        case EntityState::IDLE:
        case EntityState::WALKING:
        case EntityState::SLEEPING:
            break;
    }
}

void SoundTriggers::on_zone(const GameState& state) {
    const auto& zone = state.zone_type();
    if (!zone) {
        return;
    }
    const Track track = track_of(*zone);
    if (!last_track || *last_track != track) {
        audio.play_music(track);
        last_track = track;
    }
    if (last_zone && *last_zone != *zone) {
        audio.play(Sound::TRANSITION);
    }
    last_zone = zone;
}

void SoundTriggers::on_own_state(const GameState& state) {
    const EntityState now = state.own_state();
    if (now != last_state) {
        play_for_state(state, now);
        last_state = now;
    }
}

void SoundTriggers::on_steps(const GameState& state) {
    if (!state.own_walking()) {
        next_step_at = 0;
        return;
    }
    const uint32_t now = SDL_GetTicks();
    if (now < next_step_at) {
        return;
    }
    audio.play(step_sound(state));
    next_step_at = now + STEP_INTERVAL_MS;
    alternate_step = !alternate_step;
}

void SoundTriggers::on_inventory(const GameState& state) {
    int items = 0;
    int produce = 0;
    int seeds = 0;
    const Inventory& inventory = state.inventory();
    for (int index = 0; index < inventory.slot_count(); ++index) {
        const SlotInfo slot = inventory.slot(index);
        items += slot.amount;
        if (slot.info.item_type == SEED_ITEM) {
            seeds += slot.amount;
        } else if (slot.info.item_type == CROP_ITEM || slot.info.item_type == PRODUCT_ITEM) {
            produce += slot.amount;
        }
    }

    if (!is_settling()) {
        if (produce > last_produce) {
            audio.play(Sound::HARVEST);
        } else if (items > last_items) {
            audio.play(Sound::PICKUP);
        } else if (seeds < last_seeds) {
            audio.play(Sound::PLANT_SEED);
        }
    }
    last_items = items;
    last_produce = produce;
    last_seeds = seeds;
}

void SoundTriggers::on_coins(const GameState& state) {
    const uint32_t coins = state.status().coins;
    if (!is_settling() && coins != last_coins) {
        audio.play(Sound::COIN);
    }
    last_coins = coins;
}

void SoundTriggers::on_windows(const GameState& state) {
    if (just_started(state.open_chest().has_value(), chest_was_open)) {
        audio.play(Sound::CHEST_OPEN);
    }
    if (just_started(state.pending_gift() != nullptr, gift_was_pending)) {
        audio.play(Sound::GIFT);
    }
    if (just_started(state.day_ended().has_value(), day_was_over)) {
        audio.play(Sound::DAY_END);
    }
}
