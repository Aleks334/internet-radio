#pragma once

#include <cstdint>

#include "client_manager.hpp"

class Server {
public:
    explicit Server(int maxFileSizeMb);
    ~Server();

    bool start(int port);
    void run();

private:
    void acceptClient();
    void sendState(int clientId);
    void handleMessage(int clientId, const Message& message);
    void beginUpload(int clientId, Client& client, int requestId, const nlohmann::json& data);
    void sendResult(int clientId, int requestId, const char* code);

    int serverSocket_ = -1;
    ClientManager clientManager_;
    std::uint64_t maxFileSize_;
};
