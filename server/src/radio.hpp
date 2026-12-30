#pragma once

#include <chrono>
#include <optional>

#include "client_manager.hpp"
#include "mp3_validation.hpp"
#include "track_queue.hpp"

class Radio {
public:
    Radio(TrackQueue& queue, ClientManager& clients);
    void sendState(int clientId);
    void trackAdded(const Track& track);
    int pollTimeout() const;
    void playNextFrame();

private:
    void startIfIdle();
    void finishTrack();
    void broadcastQueueChange(nlohmann::json change);

    TrackQueue& queue_;
    ClientManager& clients_;
    Mp3Reader reader_;
    std::optional<Track> currentTrack_;
    std::chrono::steady_clock::time_point nextFrameAt_;
};
