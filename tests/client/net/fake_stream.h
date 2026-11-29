#ifndef FAKE_STREAM_H_
#define FAKE_STREAM_H_

#include <cstdint>
#include <cstring>
#include <deque>
#include <stdexcept>
#include <vector>

#include "common/byte_stream.h"

/*
    Canal en memoria para tests: lo que el protocolo envía se acumula en `written` y lo que
    recibe sale de `to_read`.
*/
class FakeStream: public ByteStream {
private:
    std::vector<uint8_t>& written;
    std::deque<uint8_t>& to_read;

public:
    FakeStream(std::vector<uint8_t>& written, std::deque<uint8_t>& to_read):
            written(written), to_read(to_read) {}

    int sendall(const void* data, unsigned int sz) override {
        const auto* bytes = static_cast<const uint8_t*>(data);
        written.insert(written.end(), bytes, bytes + sz);
        return static_cast<int>(sz);
    }

    int recvall(void* data, unsigned int sz) override {
        if (to_read.empty()) {
            return 0;
        }
        if (to_read.size() < sz) {
            throw std::runtime_error("el canal se cerró a mitad de un mensaje");
        }
        auto* bytes = static_cast<uint8_t*>(data);
        for (unsigned int i = 0; i < sz; ++i) {
            bytes[i] = to_read.front();
            to_read.pop_front();
        }
        return static_cast<int>(sz);
    }

    void shutdown(int) override {}
    int close() override { return 0; }
};

#endif  // FAKE_STREAM_H_
