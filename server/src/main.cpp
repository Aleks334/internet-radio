#include <unistd.h>

#include <iostream>

#include "port.hpp"
#include "server.hpp"

using namespace std;

int main(int argc, char** argv) {
    if (argc != 2) {
        cerr << "Usage: radio-server <port>\n";
        return EXIT_FAILURE;
    }

    int port = parsePort(argv[1]);
    if (port == 0) {
        cerr << "Invalid port: " << argv[1] << '\n';
        return EXIT_FAILURE;
    }

    Server server;
    if (!server.start(port)) {
        return EXIT_FAILURE;
    }

    cout << "Server for internet radio is running on port: " << port << endl;
    pause();  // temporary from unistd
    return EXIT_SUCCESS;
}
