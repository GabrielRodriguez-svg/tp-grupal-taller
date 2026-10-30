#ifndef __NON_EXIST_ERROR_H__
#define __NON_EXIST_ERROR_H__

#include <exception>

class NonExistError: public std::exception {
public:
    const char* what() const noexcept override { return "El path recibido no existe!"; }
};

#endif  // __NON_EXIST_ERROR_H__
