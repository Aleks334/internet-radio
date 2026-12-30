#include "mp3_validation.hpp"

#include <cstring>

using namespace std;

namespace {

int frameSize(const unsigned char* header, chrono::nanoseconds* duration) {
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
    int samples = 1152;
    int bitrate = mpeg1Bitrates[bitrateIndex];
    if (version == 2) {
        rate /= 2;
    } else if (version == 0) {
        rate /= 4;
    }
    if (version != 3) {
        samples = 576;
        bitrate = mpeg2Bitrates[bitrateIndex];
    }

    if (duration != nullptr) {
        *duration = chrono::nanoseconds(1'000'000'000LL * samples / rate);
    }
    int padding = (header[2] >> 1) & 1;
    return (samples / 8) * 1000 * bitrate / rate + padding;
}

Mp3Result skipId3(ifstream& file, streamoff& remaining) {
    remaining = file.tellg();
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
    if (!file.seekg(offset)) {
        return Mp3Result::ReadError;
    }
    remaining -= offset;
    return Mp3Result::Valid;
}

}

Mp3Result Mp3Reader::open(const string& path) {
    if (file_.is_open()) {
        file_.close();
    }
    file_.open(path, ios::binary | ios::ate);
    foundFrame_ = false;
    status_ = skipId3(file_, remaining_);
    return status_;
}

Mp3Result Mp3Reader::readFrame(string& frame, chrono::nanoseconds* duration) {
    frame.clear();
    if (status_ != Mp3Result::Valid) {
        return status_;
    }
    if (remaining_ < 4) {
        status_ = foundFrame_ && remaining_ == 0 ? Mp3Result::End : Mp3Result::Invalid;
        return status_;
    }

    unsigned char header[4];
    if (!file_.read(reinterpret_cast<char*>(header), 4)) {
        status_ = Mp3Result::ReadError;
        return status_;
    }
    if (foundFrame_ && remaining_ == 128 && memcmp(header, "TAG", 3) == 0) {
        status_ = Mp3Result::End;
        return status_;
    }

    int length = frameSize(header, duration);
    if (length < 4 || length > remaining_) {
        status_ = Mp3Result::Invalid;
        return status_;
    }

    frame.assign(reinterpret_cast<const char*>(header), 4);
    frame.resize(length);
    if (!file_.read(frame.data() + 4, length - 4)) {
        frame.clear();
        status_ = Mp3Result::ReadError;
        return status_;
    }
    foundFrame_ = true;
    remaining_ -= length;
    return Mp3Result::Valid;
}

Mp3Result validateMp3(const string& path) {
    Mp3Reader reader;
    Mp3Result result = reader.open(path);
    string frame;
    while (result == Mp3Result::Valid) {
        result = reader.readFrame(frame);
    }
    if (result == Mp3Result::End) {
        return Mp3Result::Valid;
    }
    return result;
}
