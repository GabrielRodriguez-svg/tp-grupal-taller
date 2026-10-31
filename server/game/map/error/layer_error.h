#ifndef __LAYER_ERROR_H__
#define __LAYER_ERROR_H__

#include <exception>
#include <string>

#include "../layer_type.h"

class LayerError: public std::exception {
    std::string message;

public:
    explicit LayerError(const LayerType layer_type): message("Error en la capa: ") {
        switch (layer_type) {
            case (LayerType::GROUND): {
                message += "GROUND";
            }
            case (LayerType::OBJECTS): {
                message += "OBJECTS";
            }
            case (LayerType::STRUCTURES): {
                message += "STRUCTURES";
            }
            default: {
                message += "UNKNOWN";
            }
        }
        message += "!";
    }
    const char* what() const noexcept override { return message.c_str(); }
};

#endif  // __LAYER_ERROR_H__
