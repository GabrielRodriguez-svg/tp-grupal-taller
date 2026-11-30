#include "protocol.h"

#include <cstdint>
#include <string>

#include <netinet/in.h>

#include "common/socket_closed_error.h"

void SVYProtocol::send_uint8_t(const uint8_t value) {
    auto res = stream->sendall(&value, sizeof(value));
    throw_if_is_necesary(res);
}

void SVYProtocol::send_uint16_t(const uint16_t value) {
    auto network_value = htons(value);
    auto res = stream->sendall(&network_value, sizeof(network_value));
    throw_if_is_necesary(res);
}

void SVYProtocol::send_uint32_t(uint32_t value) {
    auto network_value = htonl(value);
    auto res = stream->sendall(&network_value, sizeof(network_value));
    throw_if_is_necesary(res);
}

uint8_t SVYProtocol::recv_uint8_t() {
    uint8_t value;
    auto res = stream->recvall(&value, sizeof(value));
    throw_if_is_necesary(res);
    return value;
}

uint16_t SVYProtocol::recv_uint16_t() {
    uint16_t network_value;
    auto res = stream->recvall(&network_value, sizeof(network_value));
    throw_if_is_necesary(res);
    return ntohs(network_value);
}

uint32_t SVYProtocol::recv_uint32_t() {
    uint32_t network_value;
    auto res = stream->recvall(&network_value, sizeof(network_value));
    throw_if_is_necesary(res);
    return ntohl(network_value);
}


void SVYProtocol::send_string(const std::string& string) {
    auto size = string.size();
    send_uint16_t(size);
    auto res = stream->sendall(string.data(), string.size());
    throw_if_is_necesary(res);
}

void SVYProtocol::recv_string(std::string& string) {
    auto size = recv_uint16_t();
    string.resize(size);
    auto res = stream->recvall(string.data(), size);
    throw_if_is_necesary(res);
}

void SVYProtocol::close() {
    stream->shutdown(SHUT_RDWR);
    stream->close();
}

void SVYProtocol::throw_if_is_necesary(const int& sz_received) const {
    if (sz_received == 0) {
        throw SocketClosedError(
                "No se pudo enviar/recibir bytes. Probablemente el socket destino fue cerrado...");
    }
}
