#include "ce_sdk/archive.hpp"

#include <algorithm>
#include <memory>

#include <archive.h>
#include <archive_entry.h>

namespace CESDK {
    namespace {
        namespace fs = std::filesystem;

        using ReaderPtr = std::unique_ptr<archive, decltype(&archive_read_free)>;
        using WriterPtr = std::unique_ptr<archive, decltype(&archive_write_free)>;

#ifdef _WIN32
        fs::path EntryPath(archive_entry* e) { auto p = archive_entry_pathname_w(e); return p ? p : L""; }
        fs::path HardLink(archive_entry* e) { auto p = archive_entry_hardlink_w(e); return p ? p : L""; }
        fs::path SymLink(archive_entry* e) { auto p = archive_entry_symlink_w(e); return p ? p : L""; }
#else
        fs::path EntryPath(archive_entry* e) { auto p = archive_entry_pathname(e); return p ? p : ""; }
        fs::path HardLink(archive_entry* e) { auto p = archive_entry_hardlink(e); return p ? p : ""; }
        fs::path SymLink(archive_entry* e) { auto p = archive_entry_symlink(e); return p ? p : ""; }
#endif

        // True if the relative path cannot escape the directory it is joined to.
        bool IsContained(const fs::path& path) {
            if (path.empty() || path.has_root_path()) {
                return false;
            }

            return std::none_of(path.begin(), path.end(), [](const fs::path& part) {
                return part == "..";
            });
        }

        std::string ArchiveError(archive* a) {
            const char* message = archive_error_string(a);
            return message ? message : "unknown libarchive error";
        }
    }

    bool ExtractArchive(
        const fs::path& archive_path,
        const fs::path& destination,
        std::string& error
    ) {
        ReaderPtr reader(archive_read_new(), &archive_read_free);
        WriterPtr writer(archive_write_disk_new(), &archive_write_free);

        if (!reader || !writer) {
            error = "Failed to initialize libarchive";
            return false;
        }

        archive_read_support_format_all(reader.get());
        archive_read_support_filter_all(reader.get());

        // NOABSOLUTEPATHS is not used because we prefix the destination below;
        // entry paths are checked by IsContained instead.
        archive_write_disk_set_options(writer.get(),
            ARCHIVE_EXTRACT_TIME | ARCHIVE_EXTRACT_PERM
            | ARCHIVE_EXTRACT_SECURE_NODOTDOT | ARCHIVE_EXTRACT_SECURE_SYMLINKS);
        archive_write_disk_set_standard_lookup(writer.get());

        // SECURE_SYMLINKS also inspects the prefix, so resolve it first.
        std::error_code ec;
        const fs::path root = fs::canonical(destination, ec);

        if (ec) {
            error = "Invalid extraction directory: " + ec.message();
            return false;
        }

#ifdef _WIN32
        const int opened = archive_read_open_filename_w(reader.get(), archive_path.c_str(), 65536);
#else
        const int opened = archive_read_open_filename(reader.get(), archive_path.c_str(), 65536);
#endif

        if (opened != ARCHIVE_OK) {
            error = "Failed to open archive: " + ArchiveError(reader.get());
            return false;
        }

        archive_entry* entry = nullptr;
        std::size_t count = 0;

        while (true) {
            const int status = archive_read_next_header(reader.get(), &entry);

            if (status == ARCHIVE_EOF) {
                break;
            }

            if (status < ARCHIVE_WARN) {
                error = "Failed to read archive: " + ArchiveError(reader.get());
                return false;
            }

            const fs::path relative = EntryPath(entry).lexically_normal();

            if (relative == ".") {
                continue;
            }

            if (!IsContained(relative)) {
                error = "Archive contains an unsafe path";
                return false;
            }

            const fs::path symlink = SymLink(entry);

            if (!symlink.empty() && (symlink.has_root_path()
                || !IsContained((relative.parent_path() / symlink).lexically_normal()))) {
                error = "Archive contains a symlink that points outside the toolchain";
                return false;
            }

            const fs::path hardlink = HardLink(entry);

            if (!hardlink.empty()) {
                if (!IsContained(hardlink.lexically_normal())) {
                    error = "Archive contains an unsafe hard link";
                    return false;
                }

                const fs::path target = root / hardlink.lexically_normal();
#ifdef _WIN32
                archive_entry_copy_hardlink_w(entry, target.c_str());
#else
                archive_entry_copy_hardlink(entry, target.c_str());
#endif
            }

            const fs::path output = root / relative;
#ifdef _WIN32
            archive_entry_copy_pathname_w(entry, output.c_str());
#else
            archive_entry_copy_pathname(entry, output.c_str());
#endif

            if (archive_write_header(writer.get(), entry) < ARCHIVE_OK) {
                error = "Failed to extract: " + ArchiveError(writer.get());
                return false;
            }

            const void* block = nullptr;
            std::size_t size = 0;
            la_int64_t offset = 0;
            int data_status = ARCHIVE_OK;

            while ((data_status = archive_read_data_block(reader.get(), &block, &size, &offset)) == ARCHIVE_OK) {
                if (archive_write_data_block(writer.get(), block, size, offset) < ARCHIVE_OK) {
                    error = "Failed to write: " + ArchiveError(writer.get());
                    return false;
                }
            }

            if (data_status != ARCHIVE_EOF) {
                error = "Corrupt archive: " + ArchiveError(reader.get());
                return false;
            }

            if (archive_write_finish_entry(writer.get()) < ARCHIVE_OK) {
                error = "Failed to finish file: " + ArchiveError(writer.get());
                return false;
            }

            ++count;
        }

        if (count == 0) {
            error = "Archive is empty";
            return false;
        }

        // Applies deferred directory permissions and times.
        if (archive_write_close(writer.get()) != ARCHIVE_OK) {
            error = "Failed to finalize extraction: " + ArchiveError(writer.get());
            return false;
        }

        return true;
    }
}
