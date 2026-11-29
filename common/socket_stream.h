#ifndef SOCKET_STREAM_H_
#define SOCKET_STREAM_H_

#include <utility>

#include "common/byte_stream.h"
#include "common/socket.h"

/*
    Canal de bytes real: delega en un Socket TCP. Adapta el Socket de la cátedra a ByteStream sin
    modificarlo.
*/
class SocketStream: public ByteStream {
private:
    Socket socket;

public:
    explicit SocketStream(Socket&& connected): socket(std::move(connected)) {}

    int sendall(const void* data, unsigned int sz) override { return socket.sendall(data, sz); }
    int recvall(void* data, unsigned int sz) override { return socket.recvall(data, sz); }
    void shutdown(int how) override { socket.shutdown(how); }
    int close() override { return socket.close(); }
};

#endif  // SOCKET_STREAM_H_
