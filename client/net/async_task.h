#ifndef CLIENT_ASYNC_TASK_H_
#define CLIENT_ASYNC_TASK_H_

#include <functional>
#include <string>

#include "common/thread.h"

class AsyncTask: public Thread {
private:
    std::function<void()> work;
    std::function<void()> on_finished;
    bool has_failed;
    std::string error;

public:
    AsyncTask(std::function<void()> work, std::function<void()> on_finished);

    void run() override;

    bool failed() const;
    const std::string& error_message() const;
};

#endif  // CLIENT_ASYNC_TASK_H_
