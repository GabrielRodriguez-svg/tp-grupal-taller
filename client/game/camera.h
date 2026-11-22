#ifndef CLIENT_CAMERA_H_
#define CLIENT_CAMERA_H_

/*
    Ventana sobre el mundo: decide qué porción se ve y se mantiene centrada en el jugador sin
   salirse de los bordes del mapa.
*/
class Camera {
private:
    int view_w, view_h;
    int pos_x, pos_y;

public:
    Camera(int view_w, int view_h);

    void center_on(int x, int y, int world_w, int world_h);
    int x() const;
    int y() const;
    int view_width() const;
    int view_height() const;
};

#endif  // CLIENT_CAMERA_H_
