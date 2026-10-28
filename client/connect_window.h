#ifndef CLIENT_CONNECT_WINDOW_H_
#define CLIENT_CONNECT_WINDOW_H_

#include <QWidget>

class QLineEdit;

class ConnectWindow: public QWidget {
    Q_OBJECT
private:
    QLineEdit* host_input;
    QLineEdit* port_input;

signals:
    void connect_requested(const QString& host, const QString& port);

public:
    explicit ConnectWindow(QWidget* parent = nullptr);
};

#endif  // CLIENT_CONNECT_WINDOW_H_
