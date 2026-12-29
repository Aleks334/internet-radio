#include "number.hpp"

using namespace std;

int parseNumber(const string& text, int max) {
    int number = 0;

    for (char c : text) {
        if (c < '0' || c > '9') {
            return 0;
        }

        number = number * 10 + (c - '0');
        if (number > max) {
            return 0;
        }
    }

    return number;
}
