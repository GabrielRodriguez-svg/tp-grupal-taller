#ifndef __SENDER_H__
#define __SENDER_H__

#include "../common/queue.h"
#include "../common/request.h"
#include "../common/thread.h"

#include "clientProtocol.h"

class Sender: public Thread {
private:
    ClientProtocol protocol;  // por referencia
    Queue<Request> queue;     // por referencia

public:
    void run() override;

    ~Sender() override;
};

#endif  // __SENDER_H__
