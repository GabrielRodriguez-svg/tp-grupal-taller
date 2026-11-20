#ifndef CLIENT_CLIENT_H_
#define CLIENT_CLIENT_H_

/*
    Arranca el cliente: inicializa Qt y SDL, crea los recursos compartidos y se los pasa al `Lobby`.
*/
class Client {
public:
    int run(int& argc, char* argv[]);
};

#endif  // CLIENT_CLIENT_H_
