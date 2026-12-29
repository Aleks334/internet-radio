#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

struct Track {
    std::uint64_t id = 0;
    std::string name;
    std::string path;
};

enum class QueueResult {
    Removed,
    Reordered,
    Cleared,
    NoChange,
    StaleVersion,
    TrackNotQueued,
    BadRequest
};

class TrackQueue {
public:
    std::uint64_t version() const;
    const std::vector<Track>& tracks() const;

    Track append(const std::string& name, const std::string& path = {});
    QueueResult remove(std::uint64_t id);
    QueueResult reorder(std::uint64_t baseVersion, const std::vector<std::uint64_t>& ids);
    QueueResult clear();
    std::optional<Track> takeNext();

private:
    std::vector<Track> tracks_;
    std::uint64_t version_ = 0;
    std::uint64_t nextId_ = 1;
};
