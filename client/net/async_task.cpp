#include "net/async_task.h"

#include <exception>
#include <utility>

AsyncTask::AsyncTask(std::function<void()> work, std::function<void()> on_finished):
        work(std::move(work)), on_finished(std::move(on_finished)), has_failed(false), error() {}

void AsyncTask::run() {
    try {
        work();
    } catch (const std::exception& e) {
        has_failed = true;
        error = e.what();
    }
    on_finished();
}

bool AsyncTask::failed() const { return has_failed; }

const std::string& AsyncTask::error_message() const { return error; }
