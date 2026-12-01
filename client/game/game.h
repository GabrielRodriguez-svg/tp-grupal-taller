#ifndef CLIENT_GAME_GAME_H_
#define CLIENT_GAME_GAME_H_

#include <string>

#include <SDL2/SDL.h>
#include <SDL2pp/SDL2pp.hh>

#include "audio/audio_player.h"
#include "game/animated_character.h"
#include "game/camera.h"
#include "game/chat_box.h"
#include "game/chest_window.h"
#include "game/community_center_window.h"
#include "game/day_end_overlay.h"
#include "game/draw_queue.h"
#include "game/dropped_item_sprites.h"
#include "game/dynamic_tile_renderer.h"
#include "game/enemy_sprites.h"
#include "game/entity_smoother.h"
#include "game/entity_sprites.h"
#include "game/frame_limiter.h"
#include "game/game_completed_screen.h"
#include "game/game_state.h"
#include "game/gift_offer_window.h"
#include "game/house_renderer.h"
#include "game/inventory_window.h"
#include "game/movement_input.h"
#include "game/projectile_sprites.h"
#include "game/remote_players.h"
#include "game/settings_menu.h"
#include "game/sound_triggers.h"
#include "game/tile_loader.h"
#include "game/tileset_catalog.h"
#include "game/trap_sprites.h"
#include "game/ui/hud.h"
#include "game/ui/name_tag.h"
#include "game/ui/text_renderer.h"
#include "game/world_map_window.h"
#include "lobby/model/appearance.h"
#include "lobby/widgets/character_renderer.h"
#include "net/connection.h"

/*
    Corre una partida en una ventana SDL: es dueña de la ventana y del renderer.
*/
class Game {
private:
    SDL2pp::Window window;
    SDL2pp::Renderer renderer;
    HouseRenderer house_renderer;
    EntitySprites entity_sprites;
    EnemySprites enemy_sprites;
    ProjectileSprites projectile_sprites;
    TrapSprites trap_sprites;
    DroppedItemSprites dropped_item_sprites;
    DynamicTileRenderer dynamic_tile_renderer;
    Hud hud;
    TileLoader loader;
    TilesetCatalog catalog;
    AnimatedCharacter character;
    TextRenderer name_text;
    RemotePlayers remote_players;
    NameTag own_name;
    ChatBox chat;
    SettingsMenu menu;
    InventoryWindow inventory_window;
    ChestWindow chest_window;
    WorldMapWindow world_map_window;
    GiftOfferWindow gift_window;
    CommunityCenterWindow center_window;
    GameCompletedScreen completed_screen;
    DayEndOverlay day_end;
    MovementInput movement;
    FrameLimiter frame_limiter;
    Connection& connection;
    GameState state;
    EntitySmoother smoother;
    Camera camera;
    std::optional<std::string> current_merchant;
    SoundTriggers sounds;

    bool running;

    static std::string describe_action_result(ActionResult status);
    static std::string describe_gift_result(GiftResult result);
    void handle_events();
    void handle_game_event(const SDL_Event& event);
    void handle_menu_action(SettingsMenu::Action action);
    void handle_chat_event(const SDL_Event& event);
    void handle_inventory_event(const SDL_Event& event);
    void handle_gift_event(const SDL_Event& event);
    void handle_center_event(const SDL_Event& event);
    void open_chat();
    void open_menu();
    void on_direction_changed();
    void receive_messages();
    void update();
    void draw();
    void select_slot_from_key(SDL_Keycode key);
    void on_mouse_click(const SDL_MouseButtonEvent& click);
    void sync_day_end();
    void toggle_fullscreen();
    void open_inventory();
    void enqueue_world_entities(DrawQueue& queue);
    void draw_entity(const AllEntityInfo& entity, int x, int y);
    static bool lies_on_floor(EntityKind kind);
    void give_gift_to(EntityID receiver);
    void sync_gift_offer();
    void open_center();
    void open_completed();
    void sync_chest();
    void handle_chest_event(const SDL_Event& event);
    void open_world_map();
    void handle_world_map_event(const SDL_Event& event);
    void remember_merchant(EntityID entity_id);
    SendChatDTO address_to_merchant(const SendChatDTO& message) const;

public:
    Game(const CharacterRenderer& character_renderer, const Appearance& appearance,
         const std::string& player_name, AudioPlayer& audio, Connection& server_connection);

    void run();

    Game(const Game&) = delete;
    Game& operator=(const Game&) = delete;
};

#endif  // CLIENT_GAME_GAME_H_
