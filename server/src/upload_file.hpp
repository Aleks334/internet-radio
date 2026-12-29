#pragma once

#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <string>

enum class UploadFileResult { Ok, SizeMismatch, StorageError };

class UploadFile {
public:
    UploadFile(const std::filesystem::path& directory, std::uint64_t size);
    ~UploadFile();

    UploadFile(const UploadFile&) = delete;
    UploadFile& operator=(const UploadFile&) = delete;

    bool isOpen() const;
    const std::string& path() const;
    UploadFileResult writeChunk(const std::string& data);
    UploadFileResult finish();
    void keep();

private:
    std::FILE* file_ = nullptr;
    std::string path_;
    std::uint64_t size_;
    std::uint64_t received_ = 0;
};
