#ifndef __INPUT_H__
#define __INPUT_H__

#include <iostream>
#include <istream>
#include <string>


class Input {
private:
public:
    Input();

    bool get_line(std::string& line);

    Input(const Input&) = delete;
    Input& operator=(const Input&) = delete;

    Input(Input&&) = default;
    Input& operator=(Input&&) = default;

    ~Input() = default;
};

#endif  // __INPUT_H__
