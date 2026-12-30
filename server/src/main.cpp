#include <iostream>

#include "number.hpp"
#include "server.hpp"

using namespace std;

int main(int argc, char** argv) {
    if (argc != 2 && argc != 4) {
        cerr << "Usage: radio-server <port> [<max file size in MB> <max queue length>]\n";
        return 1;
    }

    int port = parseNumber(argv[1], 65535);
    if (port == 0) {
        cerr << "Invalid port: " << argv[1] << '\n';
        return 1;
    }

    int maxFileSizeMb = 50;
    int maxQueueLength = 100;
    if (argc == 4) {
        maxFileSizeMb = parseNumber(argv[2], 1024);
        maxQueueLength = parseNumber(argv[3], 1000);
    }
    if (maxFileSizeMb == 0 || maxQueueLength == 0) {
        cerr << "Max file size must be 1-1024 MB and max queue length 1-1000\n";
        return 1;
    }

    Server server(maxFileSizeMb, maxQueueLength);
    if (!server.start(port)) {
        return 1;
    }

    cout << "Server for internet radio is running on port: " << port << endl;
    cout << "Max file size: " << maxFileSizeMb << " MB, max queue length: " << maxQueueLength << endl;
    server.run();
    cout << endl;
    cout << "Server stopped" << endl;
    return 0;
}
