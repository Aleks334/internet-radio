#include "server.hpp"

#include "mp3_validation.hpp"

#include <fcntl.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <poll.h>
#include <sys/socket.h>
#include <unistd.h>

#include <cerrno>
#include <csignal>
#include <cstdio>
#include <iostream>
#include <vector>

using namespace std;
using nlohmann::json;

const int SEND_BUFFER_SIZE = 64 * 1024;
const int KEEPALIVE_IDLE_SECONDS = 30;
const int KEEPALIVE_INTERVAL_SECONDS = 10;
const int CONNECTION_TIMEOUT_MS = 60 * 1000;

namespace {

json trackJson(const Track& track) {
    return {{"trackId", to_string(track.id)}, {"name", track.name}};
}

}

volatile sig_atomic_t stopRequested = 0;

void handleStop(int) {
    stopRequested = 1;
}

bool setOption(int clientSocket, int level, int option, int value) {
    return setsockopt(clientSocket, level, option, &value, sizeof(value)) != -1;
}

bool configureClientSocket(int clientSocket) {
    return fcntl(clientSocket, F_SETFL, O_NONBLOCK) != -1 &&
           setOption(clientSocket, SOL_SOCKET, SO_SNDBUF, SEND_BUFFER_SIZE) &&
           setOption(clientSocket, SOL_SOCKET, SO_KEEPALIVE, 1) &&
           setOption(clientSocket, IPPROTO_TCP, TCP_KEEPIDLE, KEEPALIVE_IDLE_SECONDS) &&
           setOption(clientSocket, IPPROTO_TCP, TCP_KEEPINTVL, KEEPALIVE_INTERVAL_SECONDS) &&
           setOption(clientSocket, IPPROTO_TCP, TCP_USER_TIMEOUT, CONNECTION_TIMEOUT_MS);
}

Server::Server(int maxFileSizeMb, size_t maxQueueLength)
    : maxFileSize_(static_cast<uint64_t>(maxFileSizeMb) * 1024 * 1024),
      maxQueueLength_(maxQueueLength) {}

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

void Server::sendState(int clientId) {
    json payload;
    payload["queueVersion"] = to_string(queue_.version());
    payload["queue"] = json::array();
    for (const Track& track : queue_.tracks()) {
        payload["queue"].push_back(trackJson(track));
    }
    payload["currentTrack"] = nullptr;
    clientManager_.queueFrame(clientId, makeJsonFrame(MessageType::State, payload));
}

void Server::handleMessage(int clientId, const Message& message) {
    Client& client = clientManager_.getClient(clientId);
    if (message.type == MessageType::UploadChunk) {
        if (!client.upload) {
            return;
        }

        UploadFileResult result = client.upload->file.writeChunk(message.payload);
        if (result != UploadFileResult::Ok) {
            int requestId = client.upload->requestId;
            client.upload.reset();
            if (result == UploadFileResult::SizeMismatch) {
                sendResult(clientId, requestId, "SIZE_MISMATCH");
            } else {
                sendResult(clientId, requestId, "STORAGE_ERROR");
            }
        }
        return;
    }

    json data = json::parse(message.payload, nullptr, false);
    Request request;
    request.id = readRequestId(data);
    if (request.id == 0) {
        cout << "Client " << clientId << " sent an invalid request" << endl;
        clientManager_.disconnect(clientId);
        return;
    }
    if (!readRequestFields(message.type, data, request)) {
        sendResult(clientId, request.id, "BAD_REQUEST");
        return;
    }

    if (message.type == MessageType::UploadCancel || message.type == MessageType::UploadFinish) {
        if (!client.upload) {
            return;
        }
        if (client.upload->requestId != request.id) {
            sendResult(clientId, request.id, "BAD_REQUEST");
        } else if (message.type == MessageType::UploadCancel) {
            client.upload.reset();
            sendResult(clientId, request.id, "UPLOAD_CANCELLED");
        } else {
            finishUpload(clientId, client, request.id);
        }
        return;
    }

    if (client.upload && client.upload->requestId == request.id) {
        sendResult(clientId, request.id, "BAD_REQUEST");
        return;
    }

    switch (message.type) {
        case MessageType::UploadBegin:
            beginUpload(clientId, client, request);
            break;
        case MessageType::RemoveTrack:
            removeTrack(clientId, request);
            break;
        case MessageType::ClearQueue:
            clearQueue(clientId, request);
            break;
        case MessageType::ReorderQueue:
            reorderQueue(clientId, request);
            break;
        default:
            cout << "Client " << clientId << " sent message type " << (int)message.type << ", "
                 << message.payload.size() << " bytes" << endl;
    }
}

void Server::beginUpload(int clientId, Client& client, const Request& request) {
    if (client.upload) {
        sendResult(clientId, request.id, "UPLOAD_IN_PROGRESS");
        return;
    }
    if (request.sizeBytes > maxFileSize_) {
        sendResult(clientId, request.id, "FILE_TOO_LARGE");
        return;
    }
    if (queue_.tracks().size() >= maxQueueLength_) {
        sendResult(clientId, request.id, "QUEUE_FULL");
        return;
    }

    client.upload.emplace(request.id, request.name, request.sizeBytes);
    if (!client.upload->file.isOpen()) {
        client.upload.reset();
        sendResult(clientId, request.id, "STORAGE_ERROR");
        return;
    }
    sendResult(clientId, request.id, "UPLOAD_READY");
}

void Server::finishUpload(int clientId, Client& client, int requestId) {
    UploadFile& file = client.upload->file;
    UploadFileResult result = file.finish();
    const char* error = nullptr;
    if (result == UploadFileResult::SizeMismatch) {
        error = "SIZE_MISMATCH";
    } else if (result == UploadFileResult::StorageError) {
        error = "STORAGE_ERROR";
    } else if (queue_.tracks().size() >= maxQueueLength_) {
        error = "QUEUE_FULL";
    } else {
        Mp3Result format = validateMp3(file.path());
        if (format == Mp3Result::ReadError) {
            error = "STORAGE_ERROR";
        } else if (format == Mp3Result::Invalid) {
            error = "INVALID_MP3";
        }
    }

    if (error != nullptr) {
        client.upload.reset();
        sendResult(clientId, requestId, error);
        return;
    }

    Track track = queue_.append(client.upload->name, file.path());
    file.keep();
    client.upload.reset();

    broadcastQueueChange({{"change", "appended"}, {"track", trackJson(track)}});
    sendResult(clientId, requestId, "OK", track.id);
}

void Server::removeTrack(int clientId, const Request& request) {
    for (const Track& track : queue_.tracks()) {
        if (track.id == request.trackId) {
            unlink(track.path.c_str());
        }
    }

    if (queue_.remove(request.trackId) == QueueResult::TrackNotQueued) {
        sendConflict(clientId, request.id, "track_not_queued");
        return;
    }

    broadcastQueueChange({{"change", "removed"}, {"trackId", to_string(request.trackId)}});
    sendResult(clientId, request.id, "OK");
}

void Server::clearQueue(int clientId, const Request& request) {
    for (const Track& track : queue_.tracks()) {
        unlink(track.path.c_str());
    }

    if (queue_.clear() == QueueResult::NoChange) {
        sendResult(clientId, request.id, "NO_CHANGE");
        return;
    }

    broadcastQueueChange({{"change", "cleared"}});
    sendResult(clientId, request.id, "OK");
}

void Server::reorderQueue(int clientId, const Request& request) {
    QueueResult result = queue_.reorder(request.baseVersion, request.trackIds);
    if (result == QueueResult::StaleVersion) {
        sendConflict(clientId, request.id, "stale_version");
        return;
    }
    if (result == QueueResult::BadRequest) {
        sendResult(clientId, request.id, "BAD_REQUEST");
        return;
    }
    if (result == QueueResult::NoChange) {
        sendResult(clientId, request.id, "NO_CHANGE");
        return;
    }

    json change;
    change["change"] = "reordered";
    for (uint64_t trackId : request.trackIds) {
        change["trackIds"].push_back(to_string(trackId));
    }
    broadcastQueueChange(change);
    sendResult(clientId, request.id, "OK");
}

void Server::broadcastQueueChange(json change) {
    change["queueVersion"] = to_string(queue_.version());
    clientManager_.broadcast(makeJsonFrame(MessageType::QueueChanged, change));
}

void Server::sendConflict(int clientId, int requestId, const char* reason) {
    json data = {{"requestId", requestId}, {"code", "CONFLICT"}, {"reason", reason}};
    clientManager_.queueFrame(clientId, makeJsonFrame(MessageType::Result, data));
}

void Server::sendResult(int clientId, int requestId, const char* code, uint64_t trackId) {
    json data = {{"requestId", requestId}, {"code", code}};
    if (trackId != 0) {
        data["trackId"] = to_string(trackId);
    }
    clientManager_.queueFrame(clientId, makeJsonFrame(MessageType::Result, data));
}
