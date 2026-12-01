#ifndef CLIENT_GAME_CHAT_BOX_H_
#define CLIENT_GAME_CHAT_BOX_H_

#include <cstdint>
#include <deque>
#include <optional>
#include <string>
#include <vector>

#include <SDL2/SDL.h>
#include <SDL2pp/SDL2pp.hh>

#include "common/protocol/game/client_to_server/send_chat.h"
#include "common/protocol/game/server_to_client/chat_message.h"
#include "game/ui/border_image.h"
#include "game/ui/text_renderer.h"

/*
    Chat de la partida: muestra los ultimos mensajes recibidos y la caja donde el jugador escribe.
*/
class ChatBox {
private:
    struct Line {
        SDL2pp::Texture texture;
        uint32_t born;
    };

    SDL2pp::Renderer& renderer;
    TextRenderer text;
    BorderImage log_frame;
    BorderImage input_frame;
    std::deque<Line> lines;
    std::string typed;
    std::optional<SDL2pp::Texture> typed_texture;
    bool typing;

    static void erase_last_character(std::string& value);
    static std::optional<SendChatDTO> to_message(const std::string& value);
    static std::string format(const ChatMessageDTO& message);
    static SDL_Color color_of(KindMessage kind);
    uint8_t alpha_of(const Line& line, uint32_t now) const;
    void refresh_typed_texture();
    void draw_lines();
    void add_line(const std::string& line, SDL_Color color);
    void draw_input();
    std::vector<std::string> wrap(const std::string& line) const;
    std::vector<std::string> split_long_word(const std::string& word) const;

public:
    explicit ChatBox(SDL2pp::Renderer& renderer);

    void open();
    void close();
    bool is_typing() const;
    std::optional<SendChatDTO> handle_event(const SDL_Event& event);
    void add(const ChatMessageDTO& message);
    void add_system(const std::string& text);
    void draw();

    ChatBox(const ChatBox&) = delete;
    ChatBox& operator=(const ChatBox&) = delete;
};

#endif  // CLIENT_GAME_CHAT_BOX_H_
