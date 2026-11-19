#include "message_serializer.h"

void MessageSerializer::operator()(const ServerOp::ZoneInfoDTO& m) { protocol.send_zone_info(m); }
