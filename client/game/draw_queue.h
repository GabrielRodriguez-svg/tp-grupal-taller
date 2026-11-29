#ifndef CLIENT_GAME_DRAW_QUEUE_H_
#define CLIENT_GAME_DRAW_QUEUE_H_

#include <functional>
#include <vector>

/*
    Junta lo que hay que dibujar en un cuadro junto con su altura en pantalla y lo dibuja
    ordenado de arriba hacia abajo, así lo que está más abajo tapa a lo que tiene detrás.
*/
class DrawQueue {
private:
    struct Item {
        int y;
        std::function<void()> draw;
    };

    std::vector<Item> items;

public:
    void add(int y, std::function<void()> draw);
    void draw_all();
};

#endif  // CLIENT_GAME_DRAW_QUEUE_H_
