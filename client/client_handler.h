#ifndef __CLIENT_HANDLER_H__
#define __CLIENT_HANDLER_H__

#include "../common/queue.h"
#include "../common/request.h"
#include "../common/snapshot.h"

#include "receiver.h"
#include "sender.h"


class ClientHandler {
private:
    Queue<Snapshot> queueReceiver;
    Queue<Request> queueSender;
    Receiver receiver;
    Sender sender;

public:
    void process(const Request& rqst);

    Snapshot recv_snapshot();
};

#endif  // __CLIENT_HANDLER_H__
