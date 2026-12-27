#include "port.hpp"

using namespace std;

int parsePort(const string& text) {
    int port = 0;

    for (char c : text) {
        if (c < '0' || c > '9') {
            return 0;
        }

        port = port * 10 + (c - '0');
        if (port > 65535) {
            return 0;
        }
    }

    return port;
}
