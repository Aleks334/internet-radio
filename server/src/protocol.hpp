#pragma once

#include <cstddef>
#include <cstdint>
#include <nlohmann/json.hpp>
#include <string>
#include <vector>

enum class MessageType : std::uint8_t {
    State = 0x01,
    QueueChanged = 0x02,
    TrackStarted = 0x03,
    TrackEnded = 0x04,
    Audio = 0x05,
    Result = 0x06,

    ReorderQueue = 0x10,
    RemoveTrack = 0x11,
    ClearQueue = 0x12,
    SkipTrack = 0x13,
    UploadBegin = 0x14,
    UploadChunk = 0x15,
    UploadFinish = 0x16,
    UploadCancel = 0x17
};

struct Message {
    MessageType type;
    std::string payload;
};

struct Request {
    int id = 0;
    std::uint64_t trackId = 0;
    std::uint64_t baseVersion = 0;
    std::vector<std::uint64_t> trackIds;
    std::string name;
    std::uint64_t sizeBytes = 0;
};

const std::size_t HEADER_SIZE = 5;
const std::size_t MAX_PAYLOAD_SIZE = 64 * 1024;
const std::size_t MAX_CHUNK_SIZE = 16 * 1024;
const std::size_t MAX_NAME_SIZE = 255;

std::string makeFrame(MessageType type, const std::string& payload);
std::string makeJsonFrame(MessageType type, const nlohmann::json& data);
bool readHeader(const std::string& buffer, MessageType& type, std::uint32_t& length);
int readRequestId(const nlohmann::json& json);
bool readRequestFields(MessageType type, const nlohmann::json& json, Request& request);
