#pragma once

#include "client_manager.hpp"

class Server {
   public:
    ~Server();

    bool start(int port);
    void run();

   private:
    void acceptClient();

    int serverSocket_ = -1;
    ClientManager clientManager_;
};
