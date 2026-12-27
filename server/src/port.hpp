#pragma once

#include <string>

// Returns the port number (1-65535), or 0 if the text is not a valid port.
int parsePort(const std::string& text);
