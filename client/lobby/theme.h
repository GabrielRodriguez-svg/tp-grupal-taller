#ifndef CLIENT_THEME_H_
#define CLIENT_THEME_H_

class QApplication;

class Theme {
public:
    void apply(QApplication& app) const;
};

#endif  // CLIENT_THEME_H_
