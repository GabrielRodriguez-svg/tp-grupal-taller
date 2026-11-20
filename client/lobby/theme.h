#ifndef CLIENT_THEME_H_
#define CLIENT_THEME_H_

class QApplication;

/*
    Aplica el aspecto visual del lobby (fuente y hoja de estilos), para que ninguna
   pantalla tenga que configurar su propio estilo.
*/
class Theme {
public:
    void apply(QApplication& app) const;
};

#endif  // CLIENT_THEME_H_
