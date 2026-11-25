#ifndef __PROTOCOL_H__
#define __PROTOCOL_H__

#include <cstdint>
#include <string>
#include <utility>

#include <arpa/inet.h>

#include "socket.h"
#include "socket_closed_error.h"

class SVYProtocol {
private:
    void throw_if_is_necesary(const int& sz) const;

protected:
    Socket skt;

    void send_uint8_t(uint8_t value);

    void send_uint16_t(uint16_t value);

    void send_uint32_t(uint32_t value);

    uint8_t recv_uint8_t();

    uint16_t recv_uint16_t();

    uint32_t recv_uint32_t();

    void send_string(const std::string& string);

    void recv_string(std::string& string);

public:
    void close();

    explicit SVYProtocol(Socket&& socket): skt(std::move(socket)) {}

    ~SVYProtocol() = default;

    SVYProtocol(const SVYProtocol&) = delete;
    SVYProtocol& operator=(const SVYProtocol&) = delete;

    SVYProtocol(SVYProtocol&&) = default;
    SVYProtocol& operator=(SVYProtocol&&) = default;
};

#endif  // __PROTOCOL_H__
