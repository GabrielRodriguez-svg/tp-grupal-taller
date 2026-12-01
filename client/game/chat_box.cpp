#include "game/chat_box.h"

#include <algorithm>
#include <array>
#include <sstream>
#include <utility>

namespace {
constexpr const char* FONT_PATH = ASSETS_DIR "/fonts/PixelifySans-Bold.ttf";
constexpr const char* LOG_FRAME_PATH = ASSETS_DIR "/ui/chat_log.png";
constexpr const char* INPUT_FRAME_PATH = ASSETS_DIR "/ui/chat_input.png";
constexpr int FONT_SIZE = 16;

// marcos
constexpr int FRAME_SLICE = 4;
constexpr int FRAME_BORDER = 8;

// colores
constexpr SDL_Color WHITE = {255, 255, 255, 255};
constexpr SDL_Color PRIVATE_COLOR = {255, 170, 255, 255};
constexpr SDL_Color SYSTEM_COLOR = {255, 230, 100, 255};
constexpr SDL_Color NPC_COLOR = {150, 220, 255, 255};

// registro
constexpr std::size_t MAX_STORED_LINES = 40;
constexpr int MAX_VISIBLE_LINES = 5;
constexpr int LINE_STEP = 22;
constexpr uint32_t DISPLAY_MS = 8000;
constexpr uint32_t FADE_MS = 1500;
constexpr uint8_t OPAQUE = 255;
constexpr int BACKGROUND_ALPHA = 140;
constexpr std::size_t MAX_TYPED_BYTES = 80;

// posiciones
constexpr int MARGIN = 16;
constexpr int BOX_X = MARGIN;
constexpr int BOX_W = 380;
constexpr int INPUT_H = 30;
constexpr int PANEL_PADDING = 10;
constexpr int PANEL_Y = MARGIN;
constexpr int PANEL_H = MAX_VISIBLE_LINES * LINE_STEP + 2 * PANEL_PADDING;
constexpr int INPUT_Y = PANEL_Y + PANEL_H + 2;
constexpr int LOG_BOTTOM = PANEL_Y + PANEL_H - PANEL_PADDING;
constexpr int LOG_TEXT_X = BOX_X + PANEL_PADDING;
constexpr int LOG_TEXT_W = BOX_W - 2 * PANEL_PADDING;
constexpr int CARET_W = 2;
constexpr int CARET_MARGIN = 6;
constexpr uint32_t CARET_BLINK_MS = 500;

// comandos
constexpr const char* PRIVATE_COMMAND = "/w";
constexpr std::array<const char*, 2> CHEAT_COMMANDS = {"/vida", "/coins"};

// UTF-8
constexpr unsigned UTF8_CONTINUATION_MASK = 0xC0;
constexpr unsigned UTF8_CONTINUATION = 0x80;
}  // namespace

ChatBox::ChatBox(SDL2pp::Renderer& renderer):
        renderer(renderer),
        text(renderer, FONT_PATH, FONT_SIZE),
        log_frame(renderer, LOG_FRAME_PATH, FRAME_SLICE, FRAME_BORDER),
        input_frame(renderer, INPUT_FRAME_PATH, FRAME_SLICE, FRAME_BORDER),
        lines(),
        typed(),
        typed_texture(),
        typing(false) {}

void ChatBox::open() {
    typing = true;
    typed.clear();
    typed_texture.reset();
    SDL_StartTextInput();
}

void ChatBox::close() {
    typing = false;
    typed.clear();
    typed_texture.reset();
    SDL_StopTextInput();
}

bool ChatBox::is_typing() const { return typing; }

std::optional<SendChatDTO> ChatBox::handle_event(const SDL_Event& event) {
    if (event.type == SDL_TEXTINPUT) {
        const std::string added = event.text.text;
        if (typed.size() + added.size() <= MAX_TYPED_BYTES) {
            typed += added;
            refresh_typed_texture();
        }
    } else if (event.type == SDL_KEYDOWN) {
        switch (event.key.keysym.sym) {
            case SDLK_ESCAPE:
                close();
                break;
            case SDLK_BACKSPACE:
                erase_last_character(typed);
                refresh_typed_texture();
                break;
            case SDLK_RETURN:
            case SDLK_KP_ENTER:
                if (event.key.repeat == 0) {
                    const std::string sent = typed;
                    close();
                    return to_message(sent);
                }
                break;
            default:
                break;
        }
    }
    return std::nullopt;
}

void ChatBox::add(const ChatMessageDTO& message) {
    const std::string line = format(message);
    if (line.empty()) {
        return;
    }
    add_line(line, color_of(message.kind));
}

void ChatBox::add_system(const std::string& text) {
    if (text.empty()) {
        return;
    }
    add_line(text, SYSTEM_COLOR);
}

void ChatBox::draw() {
    renderer.SetDrawBlendMode(SDL_BLENDMODE_BLEND);
    if (typing) {
        log_frame.draw(SDL2pp::Rect(BOX_X, PANEL_Y, BOX_W, PANEL_H));
    }
    draw_lines();
    if (typing) {
        draw_input();
    }
}

// private methods

void ChatBox::erase_last_character(std::string& value) {
    while (!value.empty() && (static_cast<unsigned char>(value.back()) & UTF8_CONTINUATION_MASK) ==
                                     UTF8_CONTINUATION) {
        value.pop_back();
    }
    if (!value.empty()) {
        value.pop_back();
    }
}

std::optional<SendChatDTO> ChatBox::to_message(const std::string& value) {
    if (value.empty()) {
        return std::nullopt;
    }
    if (value.front() != '/') {
        return SendChatDTO(KindMessage::BROADCAST, value);
    }

    const std::size_t space = value.find(' ');
    const std::string command = value.substr(0, space);

    if (command == PRIVATE_COMMAND) {
        std::istringstream rest(space == std::string::npos ? std::string() :
                                                             value.substr(space + 1));
        std::string recipient;
        std::string message;
        rest >> recipient;
        std::getline(rest >> std::ws, message);
        if (recipient.empty() || message.empty()) {
            return std::nullopt;
        }
        return SendChatDTO(KindMessage::PRIVATE, recipient, message);
    }

    const bool is_cheat = std::find(CHEAT_COMMANDS.begin(), CHEAT_COMMANDS.end(), command) !=
                          CHEAT_COMMANDS.end();
    return SendChatDTO(is_cheat ? KindMessage::CHEAT : KindMessage::NPC_COMMAND, value);
}

std::string ChatBox::format(const ChatMessageDTO& message) {
    switch (message.kind) {
        case KindMessage::SYSTEM:
            return message.text;
        case KindMessage::PRIVATE:
            return "(privado) " + message.sender + ": " + message.text;
        default:
            return message.sender + ": " + message.text;
    }
}

SDL_Color ChatBox::color_of(KindMessage kind) {
    switch (kind) {
        case KindMessage::PRIVATE:
            return PRIVATE_COLOR;
        case KindMessage::SYSTEM:
            return SYSTEM_COLOR;
        case KindMessage::NPC_COMMAND:
            return NPC_COLOR;
        default:
            return WHITE;
    }
}

uint8_t ChatBox::alpha_of(const Line& line, uint32_t now) const {
    if (typing) {
        return OPAQUE;
    }
    const uint32_t age = now - line.born;
    if (age < DISPLAY_MS) {
        return OPAQUE;
    }
    if (age >= DISPLAY_MS + FADE_MS) {
        return 0;
    }
    return static_cast<uint8_t>(OPAQUE * (DISPLAY_MS + FADE_MS - age) / FADE_MS);
}

void ChatBox::refresh_typed_texture() {
    if (typed.empty()) {
        typed_texture.reset();
        return;
    }
    typed_texture.emplace(text.render(typed, WHITE));
}

void ChatBox::draw_lines() {
    const uint32_t now = SDL_GetTicks();
    int y = LOG_BOTTOM;
    int shown = 0;

    for (auto it = lines.rbegin(); it != lines.rend() && shown < MAX_VISIBLE_LINES; ++it) {
        const uint8_t alpha = alpha_of(*it, now);
        if (alpha == 0) {
            break;
        }

        y -= LINE_STEP;
        const int w = std::min(it->texture.GetWidth(), LOG_TEXT_W);
        const int h = it->texture.GetHeight();

        if (!typing) {
            renderer.SetDrawColor(0, 0, 0, static_cast<uint8_t>(BACKGROUND_ALPHA * alpha / OPAQUE));
            renderer.FillRect(
                    SDL2pp::Rect(LOG_TEXT_X - FRAME_BORDER / 2, y, w + FRAME_BORDER, LINE_STEP));
        }

        it->texture.SetAlphaMod(alpha);
        renderer.Copy(it->texture, SDL2pp::Rect(0, 0, w, h),
                      SDL2pp::Rect(LOG_TEXT_X, y + (LINE_STEP - h) / 2, w, h));
        ++shown;
    }
}

void ChatBox::add_line(const std::string& line, SDL_Color color) {
    const uint32_t now = SDL_GetTicks();
    for (const std::string& row: wrap(line)) {
        SDL2pp::Texture texture = text.render(row, color);
        texture.SetBlendMode(SDL_BLENDMODE_BLEND);
        lines.push_back(Line{std::move(texture), now});
        if (lines.size() > MAX_STORED_LINES) {
            lines.pop_front();
        }
    }
}

void ChatBox::draw_input() {
    input_frame.draw(SDL2pp::Rect(BOX_X, INPUT_Y, BOX_W, INPUT_H));

    const int inner_w = BOX_W - 2 * PANEL_PADDING - CARET_W;
    int caret_x = LOG_TEXT_X;
    if (typed_texture) {
        const int w = typed_texture->GetWidth();
        const int h = typed_texture->GetHeight();
        const int shown_w = std::min(w, inner_w);
        renderer.Copy(*typed_texture, SDL2pp::Rect(w - shown_w, 0, shown_w, h),
                      SDL2pp::Rect(caret_x, INPUT_Y + (INPUT_H - h) / 2, shown_w, h));
        caret_x += shown_w;
    }

    if ((SDL_GetTicks() / CARET_BLINK_MS) % 2 == 0) {
        renderer.SetDrawColor(WHITE.r, WHITE.g, WHITE.b, 255);
        renderer.FillRect(
                SDL2pp::Rect(caret_x, INPUT_Y + CARET_MARGIN, CARET_W, INPUT_H - 2 * CARET_MARGIN));
    }
}

std::vector<std::string> ChatBox::wrap(const std::string& line) const {
    std::vector<std::string> rows;
    std::string current;
    std::istringstream words(line);
    std::string word;

    while (words >> word) {
        const std::string candidate = current.empty() ? word : current + " " + word;
        if (text.width_of(candidate) <= LOG_TEXT_W) {
            current = candidate;
            continue;
        }

        if (!current.empty()) {
            rows.push_back(current);
        }
        std::vector<std::string> pieces = split_long_word(word);
        current = pieces.back();
        pieces.pop_back();
        rows.insert(rows.end(), pieces.begin(), pieces.end());
    }

    if (!current.empty()) {
        rows.push_back(current);
    }
    return rows;
}

std::vector<std::string> ChatBox::split_long_word(const std::string& word) const {
    std::vector<std::string> pieces;
    std::string piece;
    std::size_t position = 0;

    while (position < word.size()) {
        std::size_t end = position + 1;
        while (end < word.size() && (static_cast<unsigned char>(word[end]) &
                                     UTF8_CONTINUATION_MASK) == UTF8_CONTINUATION) {
            ++end;
        }

        const std::string character = word.substr(position, end - position);
        if (!piece.empty() && text.width_of(piece + character) > LOG_TEXT_W) {
            pieces.push_back(piece);
            piece.clear();
        }
        piece += character;
        position = end;
    }

    pieces.push_back(piece);
    return pieces;
}
