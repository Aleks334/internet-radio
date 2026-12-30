#pragma once

#include "client_manager.hpp"

class Server {
public:
    ~Server();

    bool start(int port);
    void run();

private:
    void acceptClient();
    void sendState(int clientId);
    void sendResult(int clientId, int requestId, const std::string& code);
    void handleMessage(int clientId, const Message& message);

    int serverSocket_ = -1;
    ClientManager clientManager_;
};
