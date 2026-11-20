#include "async_runner.h"

#include <QApplication>
#include <utility>

AsyncRunner::AsyncRunner(): task(), on_done() {}

void AsyncRunner::run(std::function<void()> work, std::function<void()> on_success) {
    if (task) {
        return;
    }
    on_done = std::move(on_success);
    QApplication::setOverrideCursor(Qt::WaitCursor);
    task = std::make_unique<AsyncTask>(std::move(work), [this]() {
        QMetaObject::invokeMethod(this, &AsyncRunner::on_task_finished, Qt::QueuedConnection);
    });
    task->start();
}

void AsyncRunner::on_task_finished() {
    task->join();
    const std::unique_ptr<AsyncTask> finished_task = std::move(task);
    const std::function<void()> done = std::move(on_done);

    QApplication::restoreOverrideCursor();
    emit finished();

    if (finished_task->failed()) {
        emit failed(QString::fromStdString(finished_task->error_message()));
        return;
    }
    done();
}

AsyncRunner::~AsyncRunner() {
    if (task) {
        task->join();
    }
}
