#pragma once

#include <map>
#include <string>

#include "protocol.hpp"

struct Client {
    int socket = -1;
    std::string input;
    bool disconnected = false;
};

class ClientManager {
public:
    ~ClientManager();

    void add(int socket);
    void receive(int clientId);
    bool readMessage(int clientId, Message& message);
    void disconnect(int clientId);
    void removeDisconnected();
    const std::map<int, Client>& getAll() const;

private:
    std::map<int, Client> clients;
    int nextId = 1;
};
