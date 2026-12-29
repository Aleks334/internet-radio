#include "protocol.hpp"

#include <arpa/inet.h>

#include <cstring>

using namespace std;

string makeFrame(MessageType type, const string& payload) {
    uint32_t length = htonl(payload.size());

    string frame(HEADER_SIZE, '\0');
    frame[0] = (char)type;
    memcpy(&frame[1], &length, sizeof(length));
    frame += payload;
    return frame;
}

string makeJsonFrame(MessageType type, const nlohmann::json& data) {
    return makeFrame(type, data.dump());
}
