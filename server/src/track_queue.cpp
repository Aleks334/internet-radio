#include "track_queue.hpp"

#include <unordered_map>
#include <utility>

using namespace std;

uint64_t TrackQueue::version() const {
    return version_;
}

const vector<Track>& TrackQueue::tracks() const {
    return tracks_;
}

Track TrackQueue::append(const string& name, const string& path) {
    Track track{nextId_, name, path};
    tracks_.push_back(track);
    ++nextId_;
    ++version_;
    return track;
}

optional<Track> TrackQueue::remove(uint64_t id) {
    size_t index = 0;
    for (; index < tracks_.size(); ++index) {
        if (tracks_[index].id == id) {
            break;
        }
    }

    if (index == tracks_.size()) {
        return nullopt;
    }

    Track track = move(tracks_[index]);
    tracks_.erase(tracks_.begin() + index);
    ++version_;
    return track;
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
    for (size_t i = 0; i < ids.size(); ++i) {
        uint64_t id = ids[i];
        if (!positions.contains(id)) {
            return QueueResult::BadRequest;
        }

        size_t position = positions.at(id);
        if (position != i) {
            changed = true;
        }
        reordered.push_back(tracks_[position]);
        positions.erase(id);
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
