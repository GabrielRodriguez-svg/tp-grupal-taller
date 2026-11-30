#ifndef CLIENT_GAME_SLOT_LAYOUT_H_
#define CLIENT_GAME_SLOT_LAYOUT_H_

#include <optional>

#include <SDL2pp/SDL2pp.hh>

/*
    Ubicación de una grilla de slots en pantalla: calcula el marco, la celda de cada slot y qué
    slot hay debajo de un punto. Lo usan las dos grillas de la ventana del cofre.
*/
class SlotLayout {
public:
    static constexpr int SLOT_SIZE = 48;
    static constexpr int BORDER = 12;

private:
    int x;
    int y;
    int columns;
    int count;

    static int rows_of(int columns, int count);

public:
    SlotLayout(int x, int y, int columns, int count);

    static int width_of(int columns);
    static int height_of(int columns, int count);

    SDL2pp::Rect frame() const;
    SDL2pp::Rect cell(int index) const;
    std::optional<int> slot_at(int point_x, int point_y) const;
};

#endif  // CLIENT_GAME_SLOT_LAYOUT_H_
