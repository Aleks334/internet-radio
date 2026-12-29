#pragma once

class Server {
   public:
    ~Server();

    bool start(int port);

   private:
    int listenSocket = -1;
};
