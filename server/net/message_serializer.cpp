#include "message_serializer.h"

#include "common/protocol/game/server_to_client/welcome.h"
#include "common/protocol/game/server_to_client/zone_info.h"
#include "common/protocol/game/server_to_client/zone_state.h"

void MessageSerializer::operator()(const WelcomeDTO& m) { protocol.send_welcome(m); }

void MessageSerializer::operator()(const ZoneInfoDTO& m) { protocol.send_zone_info(m); }

void MessageSerializer::operator()(const ZoneStateDTO& m) { protocol.send_zone_state(m); }
