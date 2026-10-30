#ifndef __DIRECTORY_ERROR_H__
#define __DIRECTORY_ERROR_H__

#include <exception>

class DirectoryError: public std::exception {
    const char* what() const noexcept override { return "el path recibido no es un directorio"; }
};

#endif  // __DIRECTORY_ERROR_H__
