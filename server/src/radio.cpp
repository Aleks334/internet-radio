#include "radio.hpp"

#include <unistd.h>

#include <cerrno>
#include <cstdio>
#include <iostream>
#include <utility>

using namespace std;
using nlohmann::json;

namespace {

json trackJson(const Track& track) {
    return {{"trackId", to_string(track.id)}, {"name", track.name}};
}

void removeRecording(const string& path) {
    if (unlink(path.c_str()) == -1 && errno != ENOENT) {
        perror("Nie udało się usunąć nagrania");
    }
}

}

Radio::Radio(TrackQueue& queue, ClientManager& clients) : queue_(queue), clients_(clients) {}

void Radio::sendState(int clientId) {
    json payload;
    payload["queueVersion"] = to_string(queue_.version());
    payload["queue"] = json::array();
    for (const Track& track : queue_.tracks()) {
        payload["queue"].push_back(trackJson(track));
    }

    payload["currentTrack"] = nullptr;
    if (currentTrack_) {
        payload["currentTrack"] = trackJson(*currentTrack_);
    }
    clients_.queueFrame(clientId, makeJsonFrame(MessageType::State, payload));
}

void Radio::trackAdded(const Track& track) {
    broadcastQueueChange({{"change", "appended"}, {"track", trackJson(track)}});
    startIfIdle();
}

bool Radio::skipTrack(uint64_t trackId) {
    if (!currentTrack_ || currentTrack_->id != trackId) {
        return false;
    }

    clients_.dropPendingAudio();
    finishTrack("skipped");
    return true;
}

int Radio::pollTimeout() const {
    if (!currentTrack_) {
        return -1;
    }

    chrono::steady_clock::duration wait = nextFrameAt_ - chrono::steady_clock::now();
    if (wait <= chrono::steady_clock::duration::zero()) {
        return 0;
    }
    return static_cast<int>(chrono::ceil<chrono::milliseconds>(wait).count());
}

void Radio::playNextFrame() {
    chrono::steady_clock::time_point now = chrono::steady_clock::now();
    if (!currentTrack_ || now < nextFrameAt_) {
        return;
    }

    string frame;
    chrono::nanoseconds duration;
    Mp3Result result = reader_.readFrame(frame, &duration);
    if (result != Mp3Result::Valid) {
        if (result != Mp3Result::End) {
            cerr << "Nie można odczytać nagrania " << currentTrack_->name << '\n';
        }
        finishTrack("finished");
        return;
    }

    clients_.broadcastAudio(makeFrame(MessageType::Audio, frame));
    nextFrameAt_ += duration;
    if (nextFrameAt_ <= now) {
        nextFrameAt_ = now + duration;
    }
}

void Radio::startIfIdle() {
    while (!currentTrack_) {
        optional<Track> next = queue_.takeNext();
        if (!next) {
            return;
        }

        broadcastQueueChange({{"change", "removed"}, {"trackId", to_string(next->id)}});
        Mp3Reader reader;
        if (reader.open(next->path) != Mp3Result::Valid) {
            cerr << "Nie można otworzyć nagrania " << next->name << '\n';
            removeRecording(next->path);
            continue;
        }

        reader_ = move(reader);
        currentTrack_ = move(next);
        nextFrameAt_ = chrono::steady_clock::now();
        json payload = {{"track", trackJson(*currentTrack_)}};
        clients_.broadcast(makeJsonFrame(MessageType::TrackStarted, payload));
    }
}

void Radio::finishTrack(const char* reason) {
    json payload = {{"trackId", to_string(currentTrack_->id)}, {"reason", reason}};
    clients_.broadcast(makeJsonFrame(MessageType::TrackEnded, payload));
    reader_ = Mp3Reader{};
    removeRecording(currentTrack_->path);
    currentTrack_.reset();
    startIfIdle();
}

void Radio::broadcastQueueChange(json change) {
    change["queueVersion"] = to_string(queue_.version());
    clients_.broadcast(makeJsonFrame(MessageType::QueueChanged, change));
}
