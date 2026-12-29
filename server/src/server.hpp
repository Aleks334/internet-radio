#pragma once

#include <cstddef>
#include <cstdint>

#include "client_manager.hpp"
#include "track_queue.hpp"

class Server {
public:
    Server(int maxFileSizeMb, std::size_t maxQueueLength);
    ~Server();

    bool start(int port);
    void run();

private:
    void acceptClient();
    void sendState(int clientId);
    void handleMessage(int clientId, const Message& message);
    void beginUpload(int clientId, Client& client, int requestId, const nlohmann::json& data);
    void finishUpload(int clientId, Client& client, int requestId);
    void sendResult(int clientId, int requestId, const char* code, std::uint64_t trackId = 0);

    int serverSocket_ = -1;
    ClientManager clientManager_;
    TrackQueue queue_;
    std::uint64_t maxFileSize_;
    std::size_t maxQueueLength_;
};
