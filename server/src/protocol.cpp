#include "protocol.hpp"

#include <arpa/inet.h>

#include <cstring>

using namespace std;

string makeFrame(MessageType type, const string& payload) {
    uint32_t length = htonl(payload.size());

    string frame(HEADER_SIZE, '\0');
    frame[0] = (char)type;
    memcpy(frame.data() + 1, &length, sizeof(length));
    frame += payload;
    return frame;
}

string makeJsonFrame(MessageType type, const nlohmann::json& data) {
    return makeFrame(type, data.dump());
}

bool readHeader(const string& buffer, MessageType& type, uint32_t& length) {
    type = (MessageType)buffer[0];

    uint32_t networkLength = 0;
    memcpy(&networkLength, buffer.data() + 1, sizeof(networkLength));
    length = ntohl(networkLength);

    if (type < MessageType::ReorderQueue || type > MessageType::UploadCancel) {
        return false;
    }
    if (type == MessageType::UploadChunk && length > MAX_CHUNK_SIZE) {
        return false;
    }
    return length > 0 && length <= MAX_PAYLOAD_SIZE;
}

int readRequestId(const nlohmann::json& request) {
    if (!request.contains("requestId") || !request["requestId"].is_number_unsigned()) {
        return 0;
    }

    uint64_t requestId = request["requestId"];
    return requestId <= INT32_MAX ? requestId : 0;
}
