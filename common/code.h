#ifndef __CODE_H__
#define __CODE_H__

#include <string>

struct Code {
    const std::string code;

    explicit Code(const std::string& code): code(code) {}
};

#endif  // __CODE_H__
