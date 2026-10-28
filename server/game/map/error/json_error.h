#ifndef __JSON_ERROR_H__
#define __JSON_ERROR_H__

#include <exception>
#include <string>

class JsonError: public std::exception {
private:
    std::string message;

public:
    explicit JsonError(const std::string& layer): message("Formato Json no válido: Capa ") {
        message += layer;
    }
    const char* what() const noexcept override { return message.c_str(); }
};

#endif  // __JSON_ERROR_H__
