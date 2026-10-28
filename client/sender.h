#ifndef CLIENT_SENDER_H_
#define CLIENT_SENDER_H_

#include "../common/queue.h"
#include "../common/request.h"
#include "../common/thread.h"

#include "client_protocol.h"

class Sender: public Thread {
private:
    ClientProtocol& protocol;
    Queue<Request>& queue;

public:
    Sender(ClientProtocol& protocol, Queue<Request>& queue);

    void run() override;

    ~Sender() override = default;
};

#endif  // CLIENT_SENDER_H_
