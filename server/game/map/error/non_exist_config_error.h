#ifndef __NON_EXIST_CONFIG_ERROR_H__
#define __NON_EXIST_CONFIG_ERROR_H__

#include <exception>

class NonExistConfig: public std::exception {
public:
    const char* what() const noexcept override {
        return "El path de configuracion map.json no existe";
    }
};

#endif  // __NON_EXIST_CONFIG_ERROR_H__
