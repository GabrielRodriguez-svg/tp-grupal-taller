#include "server_protocol.h"

ServerProtocol::ServerProtocol(Socket&& skt): SVYProtocol(std::move(skt)) {}

void ServerProtocol::send_snapshot(const Snapshot& snap) {}

std::optional<Request> ServerProtocol::recv_request() { return Request{}; }
