#include "track_queue.hpp"

#include <algorithm>
#include <unordered_map>
#include <utility>

using namespace std;

uint64_t TrackQueue::version() const {
    return version_;
}

const vector<Track>& TrackQueue::tracks() const {
    return tracks_;
}

Track TrackQueue::append(const string& name) {
    Track track{nextId_, name};
    tracks_.push_back(track);
    ++nextId_;
    ++version_;
    return track;
}

QueueResult TrackQueue::remove(uint64_t id) {
    auto matchesId = [id](const Track& item) {
        return item.id == id;
    };
    auto track = find_if(tracks_.begin(), tracks_.end(), matchesId);
    if (track == tracks_.end()) {
        return QueueResult::TrackNotQueued;
    }

    tracks_.erase(track);
    ++version_;
    return QueueResult::Removed;
}

QueueResult TrackQueue::reorder(uint64_t baseVersion, const vector<uint64_t>& ids) {
    if (baseVersion < version_) {
        return QueueResult::StaleVersion;
    }
    if (baseVersion > version_ || ids.size() != tracks_.size()) {
        return QueueResult::BadRequest;
    }

    unordered_map<uint64_t, size_t> positions;
    for (size_t i = 0; i < tracks_.size(); ++i) {
        positions[tracks_[i].id] = i;
    }

    vector<Track> reordered;
    bool changed = false;
    for (uint64_t id : ids) {
        auto position = positions.find(id);
        if (position == positions.end()) {
            return QueueResult::BadRequest;
        }

        if (position->second != reordered.size()) {
            changed = true;
        }
        reordered.push_back(tracks_[position->second]);
        positions.erase(position);
    }

    if (!changed) {
        return QueueResult::NoChange;
    }

    tracks_ = move(reordered);
    ++version_;
    return QueueResult::Reordered;
}

QueueResult TrackQueue::clear() {
    if (tracks_.empty()) {
        return QueueResult::NoChange;
    }

    tracks_.clear();
    ++version_;
    return QueueResult::Cleared;
}

optional<Track> TrackQueue::takeNext() {
    if (tracks_.empty()) {
        return nullopt;
    }

    Track track = move(tracks_.front());
    tracks_.erase(tracks_.begin());
    ++version_;
    return track;
}
