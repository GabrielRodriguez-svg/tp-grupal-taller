#ifndef __CHECK_CODE_H__
#define __CHECK_CODE_H__

#include <string>

struct CheckCodeDTO {
    std::string code;

    explicit CheckCodeDTO(const std::string& code): code(code) {}
};

#endif  // __CHECK_CODE_H__
