#ifndef __CLIENT_HANDLER_H__
#define __CLIENT_HANDLER_H__

#include "receiver.h"
#include "sender.h"
#include "server_protocol.h"

class ClientHandler {
private:
    ServerProtocol protocol;
    Receiver receiver;
    Sender sender;

public:
    explicit ClientHandler(Socket&& skt);

    // start the threads receiver and sender
    void start();
};

#endif  // __CLIENT_HANDLER_H__
