#ifndef __SERVER_PROTOCOL_H__
#define __SERVER_PROTOCOL_H__

#include <optional>
#include <string>
#include <utility>

#include "../../common/protocol.h"
#include "../../common/protocol/create_request.h"
#include "../../common/request.h"
#include "../../common/snapshot.h"

class ServerProtocol: public SVYProtocol {
private:
    Operation recv_operation();

    CreateRequestDTO recv_create_request();

public:
    explicit ServerProtocol(Socket&& skt);

    void send_snapshot(const Snapshot& snpt);

    std::optional<CreateRequestDTO> recv_request();
};

#endif  // __SERVER_PROTOCOL_H__
