#ifndef __REQUEST_H__
#define __REQUEST_H__

#include <cstdint>

enum class Type : uint8_t {
    create = 0x01,
    join = 0x02,
};

struct Request {
    Type type;
};

#endif  // __REQUEST_H__
