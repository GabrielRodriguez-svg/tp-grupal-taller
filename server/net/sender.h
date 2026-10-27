#ifndef __SENDER_H__
#define __SENDER_H__

#include <memory>

#include "../../common/queue.h"
#include "../../common/snapshot.h"
#include "../../common/thread.h"

#include "server_protocol.h"

using ClientQueue = std::shared_ptr<Queue<Snapshot>>;

class Sender: public Thread {
private:
    ServerProtocol& protocol;
    ClientQueue client_queue;

    void close_client_queue();

public:
    Sender(ServerProtocol& protocol, ClientQueue client_queue);

    void run() override;

    ~Sender() override;
};

#endif  // __SENDER_H__
