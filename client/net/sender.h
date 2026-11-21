#ifndef CLIENT_SENDER_H_
#define CLIENT_SENDER_H_

#include "common/queue.h"
#include "common/thread.h"
#include "net/client_protocol.h"
#include "net/client_request.h"

/*
    Hilo que saca pedidos de la cola y los manda al servidor.
*/
class Sender: public Thread {
private:
    ClientProtocol& protocol;
    Queue<ClientRequest>& queue;

public:
    Sender(ClientProtocol& protocol, Queue<ClientRequest>& queue);

    void run() override;

    ~Sender() override = default;
};

#endif  // CLIENT_SENDER_H_
