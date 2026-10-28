#ifndef CLIENT_PROTOCOL_H_
#define CLIENT_PROTOCOL_H_

#include <utility>

#include "../common/protocol.h"
#include "../common/request.h"
#include "../common/snapshot.h"

class ClientProtocol: public SVYProtocol {
private:
public:
    explicit ClientProtocol(Socket&& skt);

    void send_request(const Request& rqst);

    Snapshot recv_snapshot();

    ~ClientProtocol() = default;
};

#endif  // CLIENT_PROTOCOL_H_
