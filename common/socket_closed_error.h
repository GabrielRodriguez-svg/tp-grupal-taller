#ifndef __SOCKET_CLOSED_ERROR_H__
#define __SOCKET_CLOSED_ERROR_H__

#include <stdexcept>

// Se usa cuando durante un rcv o un send de bytes por protocolo, no se pudo enviar
class SocketClosedError: public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

#endif  // __CLIENT_CLOSED_SOCKET_ERROR_H__
