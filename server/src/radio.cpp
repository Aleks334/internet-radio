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
            if (unlink(next->path.c_str()) == -1 && errno != ENOENT) {
                perror("Nie udało się usunąć nagrania");
            }
            continue;
        }

        reader_ = move(reader);
        currentTrack_ = move(next);
        json payload = {{"track", trackJson(*currentTrack_)}};
        clients_.broadcast(makeJsonFrame(MessageType::TrackStarted, payload));
    }
}

void Radio::broadcastQueueChange(json change) {
    change["queueVersion"] = to_string(queue_.version());
    clients_.broadcast(makeJsonFrame(MessageType::QueueChanged, change));
}
