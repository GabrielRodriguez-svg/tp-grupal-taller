#include "game/game.h"

#include <array>
#include <limits>
#include <string_view>
#include <variant>

#include "game/dynamic_tile_renderer.h"

#include "window_size.h"

namespace {
static constexpr int FLOOR_LEVEL = std::numeric_limits<int>::min();
static constexpr uint8_t ITEM_TYPE_TOOL = 1;
static constexpr int HALF_TILE = ZoneRenderer::TILE_SIZE / 2;

constexpr const char* NAME_FONT_PATH = ASSETS_DIR "/fonts/PixelifySans-Bold.ttf";
constexpr int NAME_FONT_SIZE = 18;
constexpr int CHARACTER_SCALE = 2;

static constexpr std::array<std::string_view, 4> MERCHANT_NAMES = {"Marnie", "Clint", "Pierre",
                                                                   "Robin"};
}  // namespace

Game::Game(const CharacterRenderer& character_renderer, const Appearance& appearance,
           const std::string& player_name, AudioPlayer& audio, Connection& server_connection):
        window("Stardew Valley", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, WINDOW_WIDTH,
               WINDOW_HEIGHT, SDL_WINDOW_SHOWN),
        renderer(window, -1, SDL_RENDERER_ACCELERATED),
        house_renderer(renderer),
        entity_sprites(renderer),
        enemy_sprites(renderer),
        projectile_sprites(renderer),
        trap_sprites(renderer),
        dropped_item_sprites(renderer),
        dynamic_tile_renderer(renderer),
        hud(renderer),
        loader(renderer),
        catalog(renderer, REPO_ROOT "/common/tilesets.json", REPO_ROOT),
        character(renderer, character_renderer.render_sheet(appearance)),
        name_text(renderer, NAME_FONT_PATH, NAME_FONT_SIZE),
        remote_players(renderer, character_renderer, name_text),
        own_name(renderer, name_text, player_name),
        chat(renderer),
        menu(renderer, audio),
        inventory_window(renderer),
        chest_window(renderer),
        world_map_window(renderer),
        gift_window(renderer, audio),
        center_window(renderer, audio),
        completed_screen(renderer, audio),
        day_end(renderer, audio),
        movement(),
        frame_limiter(),
        connection(server_connection),
        camera(WINDOW_WIDTH, WINDOW_HEIGHT),
        sounds(audio),
        running(true) {
    renderer.SetLogicalSize(WINDOW_WIDTH, WINDOW_HEIGHT);
}

void Game::run() {
    while (running) {
        handle_events();
        receive_messages();
        update();
        draw();
        frame_limiter.wait();
    }
    connection.send_request(LeaveGameDTO{});
}

// private methods

std::string Game::describe_action_result(ActionResult status) {
    switch (status) {
        case ActionResult::INVALID_SLOT:
            return "Ese slot no es válido.";
        case ActionResult::INVALID_TARGET:
            return "No podés hacer eso ahí.";
        case ActionResult::TOO_FAR:
            return "Está demasiado lejos.";
        case ActionResult::NOT_ENOUGHT_ENERGY:
            return "No tenés energía suficiente.";
        case ActionResult::INVENTORY_FULL:
            return "Tenés el inventario lleno.";
        case ActionResult::NOT_ENOUGHT_COINS:
            return "No tenés monedas suficientes.";
        case ActionResult::NOT_ALLOWED_HERE:
            return "No se puede hacer eso en este lugar.";
        case ActionResult::NOT_READY:
            return "Todavía no está listo.";
        case ActionResult::NO_TARGET:
            return "No hay nada para hacer ahí.";
        case ActionResult::UNCONSCIOUS:
            return "Estás inconsciente.";
    }
    return "";
}

std::string Game::describe_gift_result(GiftResult result) {
    switch (result) {
        case GiftResult::ACCEPTED:
            return "Tu regalo fue aceptado.";
        case GiftResult::REFUSED:
            return "Tu regalo fue rechazado.";
        case GiftResult::EXPIRED:
            return "Tu regalo expiró sin respuesta.";
    }
    return "";
}

void Game::handle_events() {
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        if (event.type == SDL_QUIT) {
            running = false;
        } else if (event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_F11 &&
                   event.key.repeat == 0) {
            toggle_fullscreen();
        } else if (day_end.is_open()) {
            if (day_end.handle_event(event)) {
                connection.send_request(DayOkDTO{});
            }
        } else if (completed_screen.is_open()) {
            if (completed_screen.handle_event(event)) {
                completed_screen.close();
            }
        } else if (gift_window.is_open()) {
            handle_gift_event(event);
        } else if (center_window.is_open()) {
            handle_center_event(event);
        } else if (world_map_window.is_open()) {
            handle_world_map_event(event);
        } else if (chest_window.is_open()) {
            handle_chest_event(event);
        } else if (inventory_window.is_open()) {
            handle_inventory_event(event);
        } else if (menu.is_open()) {
            handle_menu_action(menu.handle_event(event));
        } else if (chat.is_typing()) {
            handle_chat_event(event);
        } else {
            handle_game_event(event);
        }
    }
}

void Game::handle_game_event(const SDL_Event& event) {
    switch (event.type) {
        case SDL_KEYDOWN:
            if (event.key.keysym.sym == SDLK_ESCAPE) {
                open_menu();
            } else if (event.key.keysym.sym == SDLK_RETURN && event.key.repeat == 0) {
                open_chat();
            } else if (event.key.keysym.sym == SDLK_e && event.key.repeat == 0) {
                open_inventory();
            } else if (event.key.keysym.sym == SDLK_c && event.key.repeat == 0) {
                open_center();
            } else if (event.key.keysym.sym == SDLK_m && event.key.repeat == 0) {
                open_world_map();
            } else if (event.key.repeat == 0 && movement.key_down(event.key.keysym.sym)) {
                on_direction_changed();
            } else if (event.key.repeat == 0) {
                select_slot_from_key(event.key.keysym.sym);
            }
            break;
        case SDL_KEYUP:
            if (movement.key_up(event.key.keysym.sym)) {
                on_direction_changed();
            }
            break;
        case SDL_WINDOWEVENT:
            if (event.window.event == SDL_WINDOWEVENT_FOCUS_LOST && movement.release_all()) {
                on_direction_changed();
            }
            break;
        case SDL_MOUSEBUTTONUP:
            on_mouse_click(event.button);
            break;
        default:
            break;
    }
}

void Game::handle_menu_action(SettingsMenu::Action action) {
    switch (action) {
        case SettingsMenu::Action::RESUME:
            menu.close();
            break;
        case SettingsMenu::Action::LEAVE_GAME:
            running = false;
            break;
        case SettingsMenu::Action::REQUEST_MULTIPLAYER_CODE:
            connection.send_request(ClientOp::MultiplayerCodeDTO{});
            break;
        case SettingsMenu::Action::NONE:
            break;
    }
}

void Game::handle_chat_event(const SDL_Event& event) {
    if (const auto message = chat.handle_event(event)) {
        connection.send_request(address_to_merchant(*message));
    }
}

void Game::handle_inventory_event(const SDL_Event& event) {
    if (const auto swap = inventory_window.handle_event(event, state.inventory())) {
        connection.send_request(*swap);
    }
}

void Game::handle_gift_event(const SDL_Event& event) {
    const std::optional<AnswerGiftDTO> answer = gift_window.handle_event(event);
    if (!answer) {
        return;
    }
    connection.send_request(AnswerGiftDTO(answer->gift_id, answer->answer));
    state.discard_pending_gift();
    gift_window.close();
}

void Game::handle_center_event(const SDL_Event& event) {
    const auto donation = center_window.handle_event(event, state);
    if (!donation) {
        return;
    }
    std::visit([this](const auto& request) { connection.send_request(request); }, *donation);
}

void Game::open_chat() {
    chat.open();
    if (movement.release_all()) {
        on_direction_changed();
    }
}

void Game::open_menu() {
    if (movement.release_all()) {
        on_direction_changed();
    }
    menu.open();
}

void Game::on_direction_changed() { connection.send_request(MoveDTO(movement.direction())); }

void Game::receive_messages() {
    while (std::optional<ServerMessage> message = connection.recv_message()) {
        if (const auto* chat_message = std::get_if<ChatMessageDTO>(&message->message)) {
            chat.add(*chat_message);
        } else if (const auto* result = std::get_if<ActionResultDTO>(&message->message)) {
            chat.add_system(describe_action_result(result->status));
        } else if (const auto* gift_result = std::get_if<GiftResultDTO>(&message->message)) {
            chat.add_system(describe_gift_result(gift_result->result));
            sounds.on_action_denied();
        } else if (std::get_if<GameCompletedDTO>(&message->message) != nullptr) {
            open_completed();
        }
        state.apply(*message);
    }
    if (const auto& code = state.multiplayer_code()) {
        menu.set_code(*code);
    }
    sync_day_end();
}

void Game::update() {
    sync_gift_offer();
    sync_chest();
    smoother.update(state);
    const auto& zone = state.zone();
    if (!zone || !state.has_own_entity()) {
        return;
    }
    sounds.update(state);
    character.set_direction(state.own_walking() ? state.own_direction() : Direction::NONE);
    character.set_state(state.own_state());
    const EntityID own_id = *state.player_id();
    camera.center_on(smoother.x_of(own_id), smoother.y_of(own_id), zone->pixel_width(),
                     zone->pixel_height());
}

void Game::draw() {
    renderer.SetDrawColor(0, 0, 0, 255);
    renderer.Clear();

    if (const auto& zone = state.zone()) {
        zone->draw(renderer, loader, camera);
        dynamic_tile_renderer.draw(renderer, state.dynamic_tiles(), camera);
        DrawQueue queue;
        remote_players.enqueue(state, smoother, camera, CHARACTER_SCALE, queue);
        enqueue_world_entities(queue);
        house_renderer.enqueue(zone->houses(), camera, queue);
        zone->enqueue_tall_tiles(renderer, loader, camera, queue);

        if (state.has_own_entity()) {
            const EntityID own_id = *state.player_id();
            const int own_x = smoother.x_of(own_id) - camera.x();
            const int own_y = smoother.y_of(own_id) - camera.y();
            queue.add(own_y, [this, own_x, own_y]() {
                character.draw(renderer, own_x, own_y, CHARACTER_SCALE);
                own_name.draw(own_x, AnimatedCharacter::top_of(own_y, CHARACTER_SCALE));
            });
        }
        queue.draw_all();

        hud.draw(state.status(), state.inventory());

        if (inventory_window.is_open()) {
            inventory_window.draw(state.inventory());
        }
        if (chest_window.is_open() && state.open_chest()) {
            chest_window.draw(state.inventory(), *state.open_chest());
        }
        if (world_map_window.is_open() && state.world_map()) {
            world_map_window.draw(*state.world_map(), state.players_on_map(), state.player_id());
        }
        if (center_window.is_open()) {
            center_window.draw(state);
        }
        chat.draw();
    }

    if (menu.is_open()) {
        menu.draw();
    }

    if (gift_window.is_open()) {
        gift_window.draw();
    }

    if (day_end.is_open()) {
        day_end.draw();
    }

    if (completed_screen.is_open()) {
        completed_screen.draw();
    }

    renderer.Present();
}

void Game::select_slot_from_key(SDL_Keycode key) {
    if (key >= SDLK_1 && key <= SDLK_9) {
        state.select_slot(key - SDLK_1);
    } else if (key == SDLK_0) {
        state.select_slot(Inventory::HOTBAR_SLOTS - 1);
    }
}

void Game::on_mouse_click(const SDL_MouseButtonEvent& click) {
    const int world_x = click.x + camera.x();
    const int world_y = click.y + camera.y();
    const uint16_t tile_x = world_x / ZoneRenderer::TILE_SIZE;
    const uint16_t tile_y = world_y / ZoneRenderer::TILE_SIZE;

    if (click.button == SDL_BUTTON_LEFT) {
        const auto slot = static_cast<ClientOp::SlotIDX>(state.inventory().selected_slot());
        connection.send_request(UseItemDTO(slot, tile_x, tile_y));
    } else if (click.button == SDL_BUTTON_RIGHT) {
        if (const auto player = state.player_at(world_x, world_y)) {
            give_gift_to(*player);
        } else if (const auto entity = state.entity_at(world_x, world_y)) {
            remember_merchant(*entity);
            sounds.on_entity_clicked(state, *entity);
            connection.send_request(InteractEntityDTO(*entity));
        } else {
            connection.send_request(InteractTileDTO(tile_x, tile_y));
        }
    }
}

void Game::sync_day_end() {
    const auto& ended = state.day_ended();
    if (ended && !day_end.is_open()) {
        menu.close();
        if (movement.release_all()) {
            on_direction_changed();
        }
        day_end.open(*ended);
    } else if (!ended && day_end.is_open()) {
        day_end.close();
    }
    if (day_end.is_open()) {
        day_end.set_progress(state.day_ok_progress().confirmed, state.day_ok_progress().total);
    }
}

void Game::toggle_fullscreen() {
    const bool is_fullscreen = (window.GetFlags() & SDL_WINDOW_FULLSCREEN_DESKTOP) != 0;
    window.SetFullscreen(is_fullscreen ? 0 : SDL_WINDOW_FULLSCREEN_DESKTOP);
}

void Game::open_inventory() {
    if (movement.release_all()) {
        on_direction_changed();
    }
    inventory_window.open();
}

void Game::enqueue_world_entities(DrawQueue& queue) {
    for (const auto& [id, entity]: state.all_entities()) {
        const int screen_x = smoother.x_of(id) + HALF_TILE - camera.x();
        const int screen_y = smoother.y_of(id) + HALF_TILE - camera.y();
        int sort_key = screen_y;
        if (lies_on_floor(entity.kind)) {
            sort_key = FLOOR_LEVEL;
        }
        queue.add(sort_key, [this, &entity, screen_x, screen_y]() {
            draw_entity(entity, screen_x, screen_y);
        });
    }
}

void Game::draw_entity(const AllEntityInfo& entity, int x, int y) {
    switch (entity.kind) {
        case EntityKind::PLAYER:
            break;  // los jugadores se dibujan con RemotePlayers y el personaje propio
        case EntityKind::ANIMAL:
        case EntityKind::NPC: {
            const bool moving = entity.state == EntityState::WALKING;
            entity_sprites.draw(renderer, entity.kind, entity.sub_type, entity.direction, moving, x,
                                y);
            break;
        }
        case EntityKind::TRAP:
            trap_sprites.draw(renderer, entity.sub_type, entity.state, entity.direction, x, y);
            break;
        case EntityKind::PROJECTILE:
            projectile_sprites.draw(renderer, entity.sub_type, entity.direction, x, y);
            break;
        case EntityKind::ENEMY:
            enemy_sprites.draw(renderer, entity.sub_type, entity.state, entity.direction, x, y);
            break;
        case EntityKind::DROPPED_ITEM:
            if (entity.slot_info) {
                dropped_item_sprites.draw(renderer, *entity.slot_info, x, y);
            }
            break;
    }
}

bool Game::lies_on_floor(EntityKind kind) {
    return kind == EntityKind::TRAP || kind == EntityKind::DROPPED_ITEM;
}

void Game::give_gift_to(EntityID receiver) {
    const int selected = state.inventory().selected_slot();
    const SlotInfo& slot = state.inventory().slot(selected);

    if (slot.amount == 0) {
        chat.add_system("Seleccioná un ítem de tu inventario para regalar.");
        return;
    }
    if (slot.info.item_type == ITEM_TYPE_TOOL) {
        chat.add_system("Las herramientas no se pueden regalar.");
        return;
    }
    connection.send_request(GiveGiftDTO(static_cast<ClientOp::SlotIDX>(selected), 1, receiver));
}

void Game::sync_gift_offer() {
    const GiftOfferDTO* offer = state.pending_gift();
    if (offer == nullptr) {
        if (gift_window.is_open()) {
            gift_window.close();
        }
        return;
    }
    if (!gift_window.is_open() || gift_window.gift_id() != offer->gift_id) {
        gift_window.open(*offer);
    }
}

void Game::open_center() {
    if (movement.release_all()) {
        on_direction_changed();
    }
    center_window.open();
}

void Game::open_completed() {
    if (movement.release_all()) {
        on_direction_changed();
    }
    completed_screen.open();
}

void Game::sync_chest() {
    const bool has_chest = state.open_chest().has_value();
    if (has_chest && !chest_window.is_open()) {
        if (movement.release_all()) {
            on_direction_changed();
        }
        chest_window.open();
    } else if (!has_chest && chest_window.is_open()) {
        chest_window.close();
    }
}

void Game::handle_chest_event(const SDL_Event& event) {
    const auto& chest = state.open_chest();
    if (!chest) {
        chest_window.close();
        return;
    }
    if (const auto transfer = chest_window.handle_event(event, state.inventory(), *chest)) {
        connection.send_request(*transfer);
    }
    if (!chest_window.is_open()) {
        state.close_chest();
    }
}

void Game::open_world_map() {
    if (!state.world_map()) {
        return;  // el mapa del mundo todavía no llegó
    }
    if (movement.release_all()) {
        on_direction_changed();
    }
    connection.send_request(ClientOp::WorldMapDTO(true));
    world_map_window.open();
}

void Game::handle_world_map_event(const SDL_Event& event) {
    const auto& world = state.world_map();
    if (!world) {
        world_map_window.close();
        return;
    }
    world_map_window.handle_event(event, *world);
    if (!world_map_window.is_open()) {
        connection.send_request(ClientOp::WorldMapDTO(false));
    }
}

void Game::remember_merchant(const EntityID entity_id) {
    const auto& entities = state.all_entities();
    const auto found = entities.find(entity_id);
    if (found == entities.end() || found->second.kind != EntityKind::NPC) {
        return;
    }
    const std::size_t merchant = found->second.sub_type;
    if (merchant < MERCHANT_NAMES.size()) {
        current_merchant = std::string(MERCHANT_NAMES[merchant]);
    }
}

SendChatDTO Game::address_to_merchant(const SendChatDTO& message) const {
    if (message.kind != KindMessage::NPC_COMMAND) {
        return message;
    }
    return SendChatDTO(KindMessage::NPC_COMMAND, current_merchant.value_or(""), message.text);
}
