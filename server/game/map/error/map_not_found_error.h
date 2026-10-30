#ifndef __MAP_NOT_FOUND_ERROR_H__
#define __MAP_NOT_FOUND_ERROR_H__

#include <exception>

class MapNotFound: public std::exception {
public:
    const char* what() const noexcept override { return "Mapa no encontrado/no disponible"; }
};

#endif  // __MAP_NOT_FOUND_ERROR_H__
