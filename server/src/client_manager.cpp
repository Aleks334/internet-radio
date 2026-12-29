#include "client_manager.hpp"

#include <sys/socket.h>
#include <unistd.h>

#include <cerrno>
#include <iostream>
#include <vector>

using namespace std;

const size_t RECEIVE_BUFFER_SIZE = 16384;

ClientManager::~ClientManager() {
    for (const pair<const int, Client>& entry : clients_) {
        close(entry.second.socket);
    }
}

void ClientManager::add(int socket) {
    int id = nextId_++;
    clients_[id].socket = socket;
    cout << "Client " << id << " connected" << endl;
}

void ClientManager::receive(int clientId) {
    char buffer[RECEIVE_BUFFER_SIZE];
    ssize_t received = recv(clients_[clientId].socket, buffer, sizeof(buffer), 0);

    if (received > 0) {
        cout << "Client " << clientId << " sent " << received << " bytes" << endl;
    } else if (received == 0 || (errno != EAGAIN && errno != EINTR)) {
        disconnect(clientId);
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
