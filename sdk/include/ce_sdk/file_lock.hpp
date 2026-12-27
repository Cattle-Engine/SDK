#pragma once

#include <filesystem>

namespace CESDK {
    // Exclusive lock between processes. The OS releases it if the process dies.
    class FileLock {
    public:
        // Does not wait; throws if the lock cannot be taken.
        explicit FileLock(const std::filesystem::path& path);
        ~FileLock();

        FileLock(const FileLock&) = delete;
        FileLock& operator=(const FileLock&) = delete;

    private:
#ifdef _WIN32
        void* mHandle = nullptr;
#else
        int mDescriptor = -1;
#endif
    };
}
