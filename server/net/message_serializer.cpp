#include "message_serializer.h"

void MessageSerializer::operator()(const ServerOp::WelcomeDTO& m) { protocol.send_welcome(m); }

void MessageSerializer::operator()(const ServerOp::ZoneInfoDTO& m) { protocol.send_zone_info(m); }

void MessageSerializer::operator()(const ServerOp::ZoneStateDTO& m) { protocol.send_zone_state(m); }
