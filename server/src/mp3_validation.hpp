#pragma once

#include <chrono>
#include <fstream>
#include <string>

enum class Mp3Result { Valid, Invalid, ReadError, End };

class Mp3Reader {
public:
    Mp3Result open(const std::string& path);
    // Valid oznacza, że frame zawiera jedną pełną ramkę MP3.
    Mp3Result readFrame(std::string& frame, std::chrono::nanoseconds* duration = nullptr);

private:
    std::ifstream file_;
    std::streamoff remaining_ = 0;
    Mp3Result status_ = Mp3Result::ReadError;
    bool foundFrame_ = false;
};

Mp3Result validateMp3(const std::string& path);
