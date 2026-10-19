#ifndef __SENDER_H__
#define __SENDER_H__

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

    ~Sender() override;
};

#endif  // __SENDER_H__
