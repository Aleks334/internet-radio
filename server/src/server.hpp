#pragma once

class Server {
   public:
    ~Server();

    bool start(int port);
    void run();

   private:
    int listenSocket = -1;
};
