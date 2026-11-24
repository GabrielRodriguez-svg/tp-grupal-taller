#ifndef __MESSAGE_SERIALIZER_H__
#define __MESSAGE_SERIALIZER_H__

#include "../../common/protocol/game/game_operations.h"
#include "../../common/protocol/game/server_to_client/welcome.h"
#include "../../common/protocol/game/server_to_client/zone_info.h"
#include "../../common/protocol/game/server_to_client/zone_state.h"

#include "server_protocol.h"

class MessageSerializer {
private:
    ServerProtocol& protocol;

public:
    explicit MessageSerializer(ServerProtocol& protocol): protocol(protocol) {}

    void operator()(const ServerOp::WelcomeDTO& m);

    void operator()(const ServerOp::ZoneInfoDTO& m);

    void operator()(const ServerOp::ZoneStateDTO& m);
};

#endif  // __MESSAGE_SERIALIZER_H__
