#pragma once

#include <cstddef>
#include <deque>
#include <map>
#include <optional>
#include <string>

#include "protocol.hpp"
#include "upload_file.hpp"

struct ClientUpload {
    ClientUpload(int id, const std::string& filename, std::uint64_t size)
        : requestId(id), name(filename), file("uploads", size) {}

    int requestId;
    std::string name;
    UploadFile file;
};

struct Client {
    int socket = -1;
    std::string input;
    std::deque<std::string> output;
    std::size_t sentBytes = 0;
    bool disconnected = false;
    std::optional<ClientUpload> upload;
};

class ClientManager {
public:
    ~ClientManager();

    int add(int socket);
    void receive(int clientId);
    bool readMessage(int clientId, Message& message);
    void queueFrame(int clientId, const std::string& frame);
    void broadcast(const std::string& frame);
    void broadcastAudio(const std::string& frame);
    void dropPendingAudio();
    void sendPending(int clientId);
    void disconnect(int clientId);
    void removeDisconnected();
    Client& getClient(int clientId);
    const std::map<int, Client>& getAll() const;

private:
    std::map<int, Client> clients_;
    int nextId_ = 1;
};
