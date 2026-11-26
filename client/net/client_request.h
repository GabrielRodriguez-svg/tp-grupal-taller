#ifndef CLIENT_REQUEST_H_
#define CLIENT_REQUEST_H_

#include "common/protocol/game/client_to_server/client_msg.h"

/*
    Lo que el cliente le pide al servidor durante la partida. Reutiliza la variante del protocolo
    para que el cliente y el servidor hablen exactamente los mismos tipos.
*/
using ClientRequest = ClientVariant;

#endif  // CLIENT_REQUEST_H_
