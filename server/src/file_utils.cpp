#include "file_utils.hpp"

#include <unistd.h>

#include <cerrno>
#include <cstdio>
#include <cstring>

using namespace std;

void removeFile(const string& path) {
    if (!path.empty() && unlink(path.c_str()) == -1 && errno != ENOENT) {
        fprintf(stderr, "Nie udało się usunąć pliku %s: %s\n", path.c_str(), strerror(errno));
    }
}
