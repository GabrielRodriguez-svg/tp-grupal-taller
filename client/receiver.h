#ifndef CLIENT_RECEIVER_H_
#define CLIENT_RECEIVER_H_

#include "../common/queue.h"
#include "../common/request.h"
#include "../common/snapshot.h"
#include "../common/thread.h"

#include "client_protocol.h"

class Receiver: public Thread {
private:
    ClientProtocol& protocol;
    Queue<Snapshot>& queue;

public:
    Receiver(ClientProtocol& protocol, Queue<Snapshot>& queue);

    void run() override;

    ~Receiver() override = default;
};

#endif  // CLIENT_RECEIVER_H_
