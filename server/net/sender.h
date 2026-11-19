#ifndef __SENDER_H__
#define __SENDER_H__

#include <memory>
#include <variant>

#include "../../common/protocol/game/game_operations.h"
#include "../../common/protocol/game/server_to_client/server_msg.h"
#include "../../common/queue.h"
#include "../../common/snapshot.h"
#include "../../common/thread.h"

#include "message_serializer.h"
#include "server_protocol.h"

using ClientQueue = std::shared_ptr<Queue<ServerOp::ServerMessage>>;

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
