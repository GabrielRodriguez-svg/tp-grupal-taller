#ifndef __RECEIVER_H__
#define __RECEIVER_H__

#include "../common/queue.h"
#include "../common/request.h"
#include "../common/snapshot.h"
#include "../common/thread.h"

#include "clientProtocol.h"

class Receiver: public Thread {
private:
    ClientProtocol& protocol;
    Queue<Snapshot>& queue;

public:
    Receiver();

    void run() override;

    ~Receiver() override;
};

#endif  // __RECEIVER_H__
