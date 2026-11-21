#ifndef __EMPTY_ERROR_H__
#define __EMPTY_ERROR_H__

#include <exception>
class EmptyError: public std::exception {
public:
    const char* what() const noexcept override { return "No hay mapas disponibles!"; }
};

#endif  // __EMPTY_ERROR_H__
