#ifndef CLIENT_CONNECT_TASK_H_
#define CLIENT_CONNECT_TASK_H_

#include <functional>
#include <memory>
#include <string>

#include "common/thread.h"
#include "net/connection.h"

class ConnectTask: public Thread {
private:
    std::string host;
    std::string port;
    std::function<void()> on_finished;
    std::unique_ptr<Connection> connection;
    std::string error;

public:
    ConnectTask(std::string host, std::string port, std::function<void()> on_finished);

    void run() override;

    bool failed() const;
    const std::string& error_message() const;
    std::unique_ptr<Connection> take_connection();
};

#endif  // CLIENT_CONNECT_TASK_H_
