#ifndef BYTE_STREAM_H_
#define BYTE_STREAM_H_

/*
    Canal por el que viajan bytes. Existe para que el protocolo no dependa de un socket de red
    concreto y pueda probarse con un canal en memoria.
*/
class ByteStream {
public:
    virtual int sendall(const void* data, unsigned int sz) = 0;
    virtual int recvall(void* data, unsigned int sz) = 0;
    virtual void shutdown(int how) = 0;
    virtual int close() = 0;

    virtual ~ByteStream() = default;
};

#endif  // BYTE_STREAM_H_
