#pragma once

#include <map>

struct Client {
    int socket = -1;
    bool disconnected = false;
};

class ClientManager {
   public:
    ~ClientManager();

    void add(int socket);
    void receive(int clientId);
    void disconnect(int clientId);
    void removeDisconnected();
    const std::map<int, Client>& getAll() const;

   private:
    std::map<int, Client> clients_;
    int nextId_ = 1;
};
