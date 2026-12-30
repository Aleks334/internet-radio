#include "protocol.hpp"

#include <arpa/inet.h>

#include <algorithm>
#include <cctype>
#include <charconv>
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

int readRequestId(const nlohmann::json& json) {
    if (!json.contains("requestId") || !json["requestId"].is_number_unsigned()) {
        return 0;
    }

    uint64_t requestId = json["requestId"];
    return requestId <= INT32_MAX ? requestId : 0;
}

bool parseUint64(const nlohmann::json& json, uint64_t& value) {
    if (!json.is_string()) {
        return false;
    }

    string text = json;
    const char* end = text.data() + text.size();
    from_chars_result result = from_chars(text.data(), end, value);
    return result.ec == errc() && result.ptr == end;
}

bool readUint64(const nlohmann::json& json, const string& field, uint64_t& value) {
    return json.contains(field) && parseUint64(json[field], value);
}

bool readTrackIds(const nlohmann::json& json, vector<uint64_t>& trackIds) {
    if (!json.contains("trackIds") || !json["trackIds"].is_array()) {
        return false;
    }

    for (const nlohmann::json& element : json["trackIds"]) {
        uint64_t trackId = 0;
        if (!parseUint64(element, trackId)) {
            return false;
        }
        trackIds.push_back(trackId);
    }
    return true;
}

bool isForbiddenInName(char c) {
    return c == '/' || c == '\\' || iscntrl((unsigned char)c);
}

bool readName(const nlohmann::json& json, string& name) {
    if (!json.contains("name") || !json["name"].is_string()) {
        return false;
    }

    name = json["name"];
    return !name.empty() && name.size() <= MAX_NAME_SIZE &&
           !any_of(name.begin(), name.end(), isForbiddenInName);
}

bool readRequestFields(MessageType type, const nlohmann::json& json, Request& request) {
    switch (type) {
        case MessageType::ReorderQueue:
            return readUint64(json, "baseVersion", request.baseVersion) &&
                   readTrackIds(json, request.trackIds);
        case MessageType::RemoveTrack:
        case MessageType::SkipTrack:
            return readUint64(json, "trackId", request.trackId);
        case MessageType::UploadBegin:
            return readName(json, request.name) &&
                   readUint64(json, "sizeBytes", request.sizeBytes) && request.sizeBytes > 0;
        default:
            return true;
    }
}
