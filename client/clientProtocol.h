#ifndef __CLIENT_PROTOCOL_H__
#define __CLIENT_PROTOCOL_H__

#include <utility>

#include "../common/protocol.h"
#include "../common/request.h"
#include "../common/snapshot.h"

class ClientProtocol: public SVYProtocol {
private:
public:
    explicit ClientProtocol(Socket&& skt): SVYProtocol(std::move(skt)) {}

    void send_request(const Request& rqst);

    Snapshot recv_snapshot();

    ~ClientProtocol();
};

#endif  // __CLIENT_PROTOCOL_H__
