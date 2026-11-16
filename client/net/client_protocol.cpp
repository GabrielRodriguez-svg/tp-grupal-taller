#include "net/client_protocol.h"

ClientProtocol::ClientProtocol(Socket&& skt): SVYProtocol(std::move(skt)) {}

void ClientProtocol::send_request(const Request& rqst) {}

Snapshot ClientProtocol::recv_snapshot() { return Snapshot{}; }
