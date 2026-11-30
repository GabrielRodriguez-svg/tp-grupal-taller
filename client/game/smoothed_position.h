#ifndef CLIENT_GAME_SMOOTHED_POSITION_H_
#define CLIENT_GAME_SMOOTHED_POSITION_H_

/*
    Posición en píxeles con la que se dibuja una entidad. Se acerca de a poco a la que informa el
    servidor, para que el movimiento no avance a saltos entre un snapshot y el siguiente.
*/
class SmoothedPosition {
private:
    double current_x;
    double current_y;

public:
    SmoothedPosition(int x, int y);

    void follow(int target_x, int target_y, double elapsed_ms);
    int x() const;
    int y() const;
};

#endif  // CLIENT_GAME_SMOOTHED_POSITION_H_
