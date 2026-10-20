#ifndef __REQUEST_H__
#define __REQUEST_H__

#include <cstdint>

// esto es provisional --> se va a tener que cambiar

enum class Type : uint8_t {
    create = 0x01,
    join = 0x02,
};

struct Request {
    Type type;
};

#endif  // __REQUEST_H__
