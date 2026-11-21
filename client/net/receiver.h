#ifndef CLIENT_RECEIVER_H_
#define CLIENT_RECEIVER_H_

#include "common/protocol/game/server_to_client/server_msg.h"
#include "common/queue.h"
#include "common/thread.h"
#include "net/client_protocol.h"

/*
    Hilo que lee mensajes del servidor y los deja en la cola para que el juego los consuma.
*/
class Receiver: public Thread {
private:
    ClientProtocol& protocol;
    Queue<ServerOp::ServerMessage>& queue;

public:
    Receiver(ClientProtocol& protocol, Queue<ServerOp::ServerMessage>& queue);

    void run() override;

    ~Receiver() override = default;
};

#endif  // CLIENT_RECEIVER_H_
