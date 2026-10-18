#ifndef __RECEIVER_H__
#define __RECEIVER_H__

#include "../common/queue.h"
#include "../common/request.h"
#include "../common/snapshot.h"
#include "../common/thread.h"

#include "server_protocol.h"

class Receiver: public Thread {
private:
    ServerProtocol protocol;  // por referencia
    Queue<Request> queue;     // por referencia

public:
    void run() override;
};

#endif  // __RECEIVER_H__
