#ifndef __SENDER_H__
#define __SENDER_H__

#include "../common/queue.h"
#include "../common/snapshot.h"
#include "../common/thread.h"

#include "server_protocol.h"

class Sender: public Thread {
private:
    ServerProtocol protocol;  // por referencia
    Queue<Snapshot> queue;    // por referencia

    void run() override;
};

#endif  // __SENDER_H__
