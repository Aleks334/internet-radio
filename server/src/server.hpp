#pragma once

#include <cstddef>
#include <cstdint>

#include "client_manager.hpp"
#include "radio.hpp"
#include "track_queue.hpp"

class Server {
public:
    Server(int maxFileSizeMb, std::size_t maxQueueLength);
    ~Server();

    bool start(int port);
    void run();

private:
    void acceptClient();
    void handleMessage(int clientId, const Message& message);
    void beginUpload(int clientId, Client& client, const Request& request);
    void finishUpload(int clientId, Client& client, int requestId);
    void removeTrack(int clientId, const Request& request);
    void clearQueue(int clientId, const Request& request);
    void reorderQueue(int clientId, const Request& request);
    void broadcastQueueChange(nlohmann::json change);
    void sendConflict(int clientId, int requestId, const char* reason);
    void sendResult(int clientId, int requestId, const char* code, std::uint64_t trackId = 0);

    int serverSocket_ = -1;
    ClientManager clientManager_;
    TrackQueue queue_;
    Radio radio_{queue_, clientManager_};
    std::uint64_t maxFileSize_;
    std::size_t maxQueueLength_;
};
