#ifndef __FILE_ERROR_H__
#define __FILE_ERROR_H__

#include <exception>

class FileError: public std::exception {
public:
    const char* what() const noexcept override {
        return "Error: parece ser que el archivo no existe!";
    }
};

#endif  // __FILE_ERROR_H__
