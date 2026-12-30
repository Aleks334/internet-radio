#pragma once

#include <string>

enum class Mp3Result { Valid, Invalid, ReadError };

Mp3Result validateMp3(const std::string& path);
