#ifndef CLIENT_LOBBY_ASYNC_RUNNER_H_
#define CLIENT_LOBBY_ASYNC_RUNNER_H_

#include <QObject>
#include <QString>
#include <functional>
#include <memory>

#include "net/async_task.h"

/*
    El objetivo de esta clase es evitar congelar la interfaz cuando se hace alguna operación de red,
   ejecutando la misma en un hilo aparte.
*/
class AsyncRunner: public QObject {
    Q_OBJECT
private:
    std::unique_ptr<AsyncTask> task;
    std::function<void()> on_done;

    void on_task_finished();

signals:
    void finished();
    void failed(const QString& message);

public:
    AsyncRunner();

    void run(std::function<void()> work, std::function<void()> on_success);

    ~AsyncRunner() override;
};

#endif  // CLIENT_LOBBY_ASYNC_RUNNER_H_
