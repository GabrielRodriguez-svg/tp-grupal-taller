#ifndef CLIENT_CONNECTION_H_
#define CLIENT_CONNECTION_H_

#include <optional>
#include <utility>

#include "../common/queue.h"
#include "../common/request.h"
#include "../common/snapshot.h"

#include "client_protocol.h"
#include "receiver.h"
#include "sender.h"


class Connection {
private:
    Queue<Snapshot> queueReceiver;
    Queue<Request> queueSender;
    ClientProtocol protocol;
    Receiver receiver;
    Sender sender;
    bool started;

    void shutdown();

public:
    explicit Connection(Socket&& skt);

    // starts the conection (needed for start the receiver and sender threads)
    void start();

    // stops the connection
    void stop();

    void process(const Request& rqst);

    std::optional<Snapshot> recv_snapshot();

    Connection(const Connection&) = delete;
    Connection& operator=(const Connection&) = delete;

    Connection(Connection&&) = delete;
    Connection& operator=(Connection&&) = delete;

    ~Connection();
};

#endif  // CLIENT_CONNECTION_H_
