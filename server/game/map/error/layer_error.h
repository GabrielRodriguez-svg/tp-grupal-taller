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
            case (LayerType::LAND):
                message += "LAND";
                break;
            case (LayerType::DECORATION_LAND):
                message += "DECORATION_LAND";
                break;
            case (LayerType::STRUCTURES): {
                message += "STRUCTURES";
                break;
            }
            case (LayerType::EXTRA):
                message += "EXTRA";
                break;
            default: {
                message += "UNKNOWN";
                break;
            }
        }
        message += "!";
    }
    const char* what() const noexcept override { return message.c_str(); }
};

#endif  // __LAYER_ERROR_H__
