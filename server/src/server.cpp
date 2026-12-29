#include "server.hpp"

#include <fcntl.h>
#include <netinet/in.h>
#include <poll.h>
#include <sys/socket.h>
#include <unistd.h>

#include <cerrno>
#include <csignal>
#include <cstdio>
#include <iostream>
#include <vector>

using namespace std;

const int SEND_BUFFER_SIZE = 64 * 1024;

volatile sig_atomic_t stopRequested = 0;

void handleStop(int) {
    stopRequested = 1;
}

bool configureClientSocket(int clientSocket) {
    if (fcntl(clientSocket, F_SETFL, O_NONBLOCK) == -1) {
        return false;
    }
    return setsockopt(clientSocket, SOL_SOCKET, SO_SNDBUF, &SEND_BUFFER_SIZE,
                      sizeof(SEND_BUFFER_SIZE)) != -1;
}

Server::~Server() {
    if (serverSocket_ != -1) {
        close(serverSocket_);
    }
}

bool Server::start(int port) {
    serverSocket_ = socket(AF_INET, SOCK_STREAM | SOCK_NONBLOCK, 0);
    if (serverSocket_ == -1) {
        perror("Cannot create socket");
        return false;
    }

    int enabled = 1;
    if (setsockopt(serverSocket_, SOL_SOCKET, SO_REUSEADDR, &enabled, sizeof(enabled)) == -1) {
        perror("Cannot set SO_REUSEADDR");
        return false;
    }

    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = htonl(INADDR_ANY);
    address.sin_port = htons(port);
    if (bind(serverSocket_, (sockaddr*)&address, sizeof(address)) == -1) {
        perror("Cannot bind port");
        return false;
    }

    if (listen(serverSocket_, SOMAXCONN) == -1) {
        perror("Cannot listen");
        return false;
    }

    signal(SIGINT, handleStop);
    signal(SIGTERM, handleStop);

    return true;
}

void Server::run() {
    while (!stopRequested) {
        vector<pollfd> polls;
        vector<int> clientIds;

        polls.push_back({serverSocket_, POLLIN, 0});
        for (const pair<const int, Client>& entry : clientManager_.getAll()) {
            clientIds.push_back(entry.first);

            short events = POLLIN;
            if (!entry.second.output.empty()) {
                events |= POLLOUT;
            }
            polls.push_back({entry.second.socket, events, 0});
        }

        if (poll(polls.data(), polls.size(), -1) == -1) {
            if (errno == EINTR) {
                continue;
            }
            perror("Cannot poll");
            return;
        }

        for (size_t i = 0; i < clientIds.size(); i++) {
            if (polls[i + 1].revents & POLLOUT) {
                clientManager_.sendPending(clientIds[i]);
            }
            if (polls[i + 1].revents & ~POLLOUT) {
                clientManager_.receive(clientIds[i]);

                Message message;
                while (clientManager_.readMessage(clientIds[i], message)) {
                    handleMessage(clientIds[i], message);
                }
            }
        }
        clientManager_.removeDisconnected();

        if (polls[0].revents != 0) {
            acceptClient();
        }
    }
}

void Server::acceptClient() {
    int clientSocket = accept(serverSocket_, nullptr, nullptr);

    if (clientSocket == -1) {
        if (errno != EAGAIN && errno != EINTR) {
            perror("Cannot accept client");
        }
        return;
    }

    if (!configureClientSocket(clientSocket)) {
        perror("Cannot configure client socket");
        close(clientSocket);
        return;
    }

    int clientId = clientManager_.add(clientSocket);
    sendState(clientId);
}

// temporary, radio will send the real state
void Server::sendState(int clientId) {
    nlohmann::json payload;
    payload["queueVersion"] = "0";
    payload["queue"] = nlohmann::json::array();
    payload["currentTrack"] = nullptr;
    clientManager_.queueFrame(clientId, makeJsonFrame(MessageType::State, payload));
}

void Server::handleMessage(int clientId, const Message& message) {
    cout << "Client " << clientId << " sent message type " << (int)message.type << ", "
         << message.payload.size() << " bytes" << endl;
}
