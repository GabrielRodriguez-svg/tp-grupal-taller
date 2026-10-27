#ifndef __SERVER_PROTOCOL_H__
#define __SERVER_PROTOCOL_H__

#include <optional>
#include <utility>

#include "../../common/protocol.h"
#include "../../common/request.h"
#include "../../common/snapshot.h"

class ServerProtocol: public SVYProtocol {
private:
public:
    explicit ServerProtocol(Socket&& skt);

    void send_snapshot(const Snapshot& snpt);

    std::optional<Request> recv_request();
};

#endif  // __SERVER_PROTOCOL_H__
