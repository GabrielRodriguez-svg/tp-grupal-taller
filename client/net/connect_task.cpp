#include "net/connect_task.h"

#include <exception>
#include <utility>

ConnectTask::ConnectTask(std::string host, std::string port, std::function<void()> on_finished):
        host(std::move(host)),
        port(std::move(port)),
        on_finished(std::move(on_finished)),
        connection(),
        error() {}

void ConnectTask::run() {
    try {
        connection = std::make_unique<Connection>(Socket(host.c_str(), port.c_str()));
    } catch (const std::exception& e) {
        error = e.what();
    }
    on_finished();
}

bool ConnectTask::failed() const { return !error.empty(); }

const std::string& ConnectTask::error_message() const { return error; }

std::unique_ptr<Connection> ConnectTask::take_connection() { return std::move(connection); }
