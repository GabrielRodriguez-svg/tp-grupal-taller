#ifndef __DIMENSION_ERROR_H__
#define __DIMENSION_ERROR_H__

#include <exception>

class InvalidDimensions: public std::exception {
public:
    const char* what() const noexcept override { return "Dimensiones del mapa inválidas"; }
};

#endif  // __DIMENSION_ERROR_H__
