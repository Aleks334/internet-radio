#include <iostream>

#include "port.hpp"
#include "server.hpp"

using namespace std;

int main(int argc, char** argv) {
    if (argc != 2) {
        cerr << "Usage: radio-server <port>\n";
        return 1;
    }

    int port = parsePort(argv[1]);
    if (port == 0) {
        cerr << "Invalid port: " << argv[1] << '\n';
        return 1;
    }

    Server server;
    if (!server.start(port)) {
        return 1;
    }

    cout << "Server for internet radio is running on port: " << port << endl;
    server.run();
    cout << endl;
    cout << "Server stopped" << endl;
    return 0;
}
