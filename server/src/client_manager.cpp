#include "client_manager.hpp"

#include <sys/socket.h>
#include <unistd.h>

#include <cerrno>
#include <iostream>
#include <vector>

using namespace std;

const size_t RECEIVE_BUFFER_SIZE = 16384;
const size_t MAX_PENDING_FRAMES = 200; // ~5 sec of mp3 audio
const size_t MAX_PENDING_BYTES = 4 * 1024 * 1024;

void removeUnsentAudio(Client& client) {
    deque<string> remaining;
    for (size_t i = 0; i < client.output.size(); i++) {
        const string& frame = client.output[i];
        bool isAudio = frame[0] == (char)MessageType::Audio;
        bool isPartlySent = i == 0 && client.sentBytes > 0;

        if (!isAudio || isPartlySent) {
            remaining.push_back(frame);
        } else {
            client.pendingBytes -= frame.size();
        }
    }
    client.output = remaining;
}

ClientManager::~ClientManager() {
    for (const pair<const int, Client>& entry : clients_) {
        close(entry.second.socket);
    }
}

int ClientManager::add(int socket) {
    int id = nextId_++;
    clients_[id].socket = socket;
    cout << "Client " << id << " connected" << endl;
    return id;
}

void ClientManager::receive(int clientId) {
    Client& client = clients_[clientId];
    char buffer[RECEIVE_BUFFER_SIZE];
    ssize_t received = recv(client.socket, buffer, sizeof(buffer), 0);

    if (received > 0) {
        client.input.append(buffer, received);
    } else if (received == 0 || (errno != EAGAIN && errno != EINTR)) {
        disconnect(clientId);
    }
}

bool ClientManager::readMessage(int clientId, Message& message) {
    Client& client = clients_[clientId];
    if (client.disconnected || client.input.size() < HEADER_SIZE) {
        return false;
    }

    uint32_t length = 0;
    if (!readHeader(client.input, message.type, length)) {
        cout << "Client " << clientId << " sent an invalid header" << endl;
        disconnect(clientId);
        return false;
    }

    if (client.input.size() < HEADER_SIZE + length) {
        return false;
    }

    message.payload = client.input.substr(HEADER_SIZE, length);
    client.input.erase(0, HEADER_SIZE + length);
    return true;
}

void ClientManager::queueFrame(int clientId, const string& frame) {
    Client& client = clients_[clientId];
    client.output.push_back(frame);
    client.pendingBytes += frame.size();

    if (client.pendingBytes > MAX_PENDING_BYTES) {
        disconnect(clientId);
    }
}

void ClientManager::broadcast(const string& frame) {
    for (const pair<const int, Client>& entry : clients_) {
        queueFrame(entry.first, frame);
    }
}

void ClientManager::broadcastAudio(const string& frame) {
    for (pair<const int, Client>& entry : clients_) {
        if (entry.second.output.size() >= MAX_PENDING_FRAMES) {
            removeUnsentAudio(entry.second);
        }
        queueFrame(entry.first, frame);
    }
}

void ClientManager::dropPendingAudio() {
    for (pair<const int, Client>& entry : clients_) {
        removeUnsentAudio(entry.second);
    }
}

void ClientManager::sendPending(int clientId) {
    Client& client = clients_[clientId];

    while (!client.output.empty()) {
        const string& frame = client.output.front();
        ssize_t sent = send(client.socket, frame.data() + client.sentBytes,
                            frame.size() - client.sentBytes, MSG_NOSIGNAL);
        if (sent == -1) {
            if (errno != EAGAIN && errno != EINTR) {
                disconnect(clientId);
            }
            return;
        }

        client.sentBytes += sent;
        if (client.sentBytes == frame.size()) {
            client.pendingBytes -= frame.size();
            client.output.pop_front();
            client.sentBytes = 0;
        }
    }
}

void ClientManager::disconnect(int clientId) {
    clients_[clientId].disconnected = true;
}

void ClientManager::removeDisconnected() {
    vector<int> disconnectedIds;
    for (const pair<const int, Client>& entry : clients_) {
        if (entry.second.disconnected) {
            disconnectedIds.push_back(entry.first);
        }
    }

    for (int id : disconnectedIds) {
        close(clients_[id].socket);
        clients_.erase(id);
        cout << "Client " << id << " disconnected" << endl;
    }
}

const map<int, Client>& ClientManager::getAll() const {
    return clients_;
}
