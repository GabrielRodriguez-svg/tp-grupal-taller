#ifndef CLIENT_IMAGE_BUTTON_H_
#define CLIENT_IMAGE_BUTTON_H_

#include <QAbstractButton>
#include <QPixmap>
#include <QString>

class ImageButton: public QAbstractButton {
    Q_OBJECT

private:
    QPixmap normal;
    QPixmap hover;

protected:
    void paintEvent(QPaintEvent* event) override;

public:
    ImageButton(const QString& sprite_path, const QString& label, QWidget* parent = nullptr);
};

#endif  // CLIENT_IMAGE_BUTTON_H_
