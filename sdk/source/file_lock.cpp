#include "ce_sdk/file_lock.hpp"

#include <stdexcept>

#ifdef _WIN32
    #include <windows.h>
#else
    #include <fcntl.h>
    #include <sys/file.h>
    #include <unistd.h>
#endif

namespace CESDK {
    namespace {
        constexpr const char* kLockError =
            "Could not lock the toolchain registry; is another install or uninstall running?";
    }

#ifdef _WIN32
    FileLock::FileLock(const std::filesystem::path& path) {
        // A share mode of 0 stops any other process from opening the file.
        mHandle = CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);

        if (mHandle == INVALID_HANDLE_VALUE) {
            throw std::runtime_error(kLockError);
        }
    }

    FileLock::~FileLock() {
        CloseHandle(mHandle);
    }
#else
    FileLock::FileLock(const std::filesystem::path& path) {
        mDescriptor = open(path.c_str(), O_RDWR | O_CREAT | O_CLOEXEC, 0644);

        if (mDescriptor < 0 || flock(mDescriptor, LOCK_EX | LOCK_NB) != 0) {
            if (mDescriptor >= 0) {
                close(mDescriptor);
            }

            throw std::runtime_error(kLockError);
        }
    }

    FileLock::~FileLock() {
        close(mDescriptor);
    }
#endif
}
