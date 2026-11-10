#ifndef CLIENT_CODE_OVERLAY_H_
#define CLIENT_CODE_OVERLAY_H_

#include <QString>
#include <QWidget>

class QFrame;
class QLineEdit;

class CodeOverlay: public QWidget {
    Q_OBJECT

private:
    QFrame* panel;
    QLineEdit* code_input;

    void submit();

public:
    explicit CodeOverlay(QWidget* parent);

    void open();
    void close_overlay();

signals:
    void code_submitted(const QString& code);

protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;
    bool eventFilter(QObject* watched, QEvent* event) override;
};

#endif  // CLIENT_CODE_OVERLAY_H_
