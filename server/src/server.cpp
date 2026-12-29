#include "server.hpp"

#include <netinet/in.h>
#include <poll.h>
#include <sys/socket.h>
#include <unistd.h>

#include <cerrno>
#include <csignal>
#include <cstdio>

volatile sig_atomic_t stopRequested = 0;

void handleStop(int) {
    stopRequested = 1;
}

Server::~Server() {
    if (listenSocket != -1) {
        close(listenSocket);
    }
}

bool Server::start(int port) {
    listenSocket = socket(AF_INET, SOCK_STREAM | SOCK_NONBLOCK, 0);
    if (listenSocket == -1) {
        perror("Cannot create socket");
        return false;
    }

    int enabled = 1;
    if (setsockopt(listenSocket, SOL_SOCKET, SO_REUSEADDR, &enabled, sizeof(enabled)) == -1) {
        perror("Cannot set SO_REUSEADDR");
        return false;
    }

    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = htonl(INADDR_ANY);
    address.sin_port = htons(port);
    if (bind(listenSocket, (sockaddr*)&address, sizeof(address)) == -1) {
        perror("Cannot bind port");
        return false;
    }

    if (listen(listenSocket, SOMAXCONN) == -1) {
        perror("Cannot listen");
        return false;
    }

    signal(SIGINT, handleStop);
    signal(SIGTERM, handleStop);

    return true;
}

void Server::run() {
    while (!stopRequested) {
        if (poll(nullptr, 0, -1) == -1 && errno != EINTR) {
            perror("Cannot poll");
            return;
        }
    }
}
