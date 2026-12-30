#include "upload_file.hpp"

#include <unistd.h>

#include <cerrno>
#include <cstdlib>

using namespace std;

UploadFile::UploadFile(const filesystem::path& directory, uint64_t size) : size_(size) {
    error_code error;
    filesystem::create_directories(directory, error);
    if (error) {
        return;
    }

    path_ = (directory / "upload-XXXXXX").string();
    int fd = mkstemp(path_.data());
    if (fd == -1) {
        path_.clear();
        return;
    }

    file_ = fdopen(fd, "wb");
    if (file_ == nullptr) {
        close(fd);
    }
}

UploadFile::~UploadFile() {
    if (file_ != nullptr) {
        fclose(file_);
    }
    if (!path_.empty() && unlink(path_.c_str()) == -1 && errno != ENOENT) {
        perror("Nie udało się usunąć pliku tymczasowego");
    }
}

bool UploadFile::isOpen() const {
    return file_ != nullptr;
}

const string& UploadFile::path() const {
    return path_;
}

UploadFileResult UploadFile::writeChunk(const string& data) {
    if (!isOpen()) {
        return UploadFileResult::StorageError;
    }
    if (data.size() > size_ - received_) {
        return UploadFileResult::SizeMismatch;
    }
    if (fwrite(data.data(), 1, data.size(), file_) != data.size()) {
        return UploadFileResult::StorageError;
    }

    received_ += data.size();
    return UploadFileResult::Ok;
}

UploadFileResult UploadFile::finish() {
    if (!isOpen()) {
        return UploadFileResult::StorageError;
    }
    if (received_ != size_) {
        return UploadFileResult::SizeMismatch;
    }

    int result = fclose(file_);
    file_ = nullptr;
    if (result != 0) {
        return UploadFileResult::StorageError;
    }
    return UploadFileResult::Ok;
}

void UploadFile::keep() {
    path_.clear();
}
