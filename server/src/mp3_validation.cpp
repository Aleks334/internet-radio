#include "mp3_validation.hpp"

#include <cstring>
#include <fstream>

using namespace std;

namespace {

int frameSize(const unsigned char* header) {
    int version = (header[1] >> 3) & 3;
    int layer = (header[1] >> 1) & 3;
    int bitrateIndex = header[2] >> 4;
    int rateIndex = (header[2] >> 2) & 3;
    if (header[0] != 0xff || (header[1] & 0xe0) != 0xe0 || version == 1 ||
        layer != 1 || bitrateIndex == 0 || bitrateIndex == 15 || rateIndex == 3) {
        return 0;
    }

    const int mpeg1Bitrates[] = {0, 32, 40, 48, 56, 64, 80, 96, 112, 128, 160, 192, 224, 256, 320};
    const int mpeg2Bitrates[] = {0, 8, 16, 24, 32, 40, 48, 56, 64, 80, 96, 112, 128, 144, 160};
    const int sampleRates[] = {44100, 48000, 32000};
    int rate = sampleRates[rateIndex];
    int padding = (header[2] >> 1) & 1;
    if (version == 3) {
        return 144000 * mpeg1Bitrates[bitrateIndex] / rate + padding;
    }
    if (version == 2) {
        rate /= 2;
    } else {
        rate /= 4;
    }
    return 72000 * mpeg2Bitrates[bitrateIndex] / rate + padding;
}

}

Mp3Result validateMp3(const string& path) {
    ifstream file(path, ios::binary | ios::ate);
    streamoff remaining = file.tellg();
    if (remaining < 0) {
        return Mp3Result::ReadError;
    }
    if (remaining < 10) {
        return Mp3Result::Invalid;
    }

    unsigned char header[10];
    file.seekg(0);
    if (!file.read(reinterpret_cast<char*>(header), 10)) {
        return Mp3Result::ReadError;
    }

    streamoff offset = 0;
    if (memcmp(header, "ID3", 3) == 0) {
        if (header[3] < 2 || header[3] > 4) {
            return Mp3Result::Invalid;
        }
        for (int i = 6; i < 10; ++i) {
            if (header[i] > 127) {
                return Mp3Result::Invalid;
            }
            offset = offset * 128 + header[i];
        }
        offset += 10;
        if (header[3] == 4 && (header[5] & 0x10)) {
            offset += 10;
        }
    }
    if (offset >= remaining) {
        return Mp3Result::Invalid;
    }
    file.seekg(offset);
    remaining -= offset;

    bool foundFrame = false;
    char frameData[1441];
    while (remaining >= 4) {
        if (!file.read(reinterpret_cast<char*>(header), 4)) {
            return Mp3Result::ReadError;
        }
        if (foundFrame && remaining == 128 && memcmp(header, "TAG", 3) == 0) {
            return Mp3Result::Valid;
        }
        int length = frameSize(header);
        if (length < 4 || length > remaining) {
            return Mp3Result::Invalid;
        }
        if (!file.read(frameData, length - 4)) {
            return Mp3Result::ReadError;
        }
        foundFrame = true;
        remaining -= length;
    }
    return foundFrame && remaining == 0 ? Mp3Result::Valid : Mp3Result::Invalid;
}
