#include "vault/vault_store.hpp"

#include <algorithm>
#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <limits>
#include <system_error>
#include <vector>

#if defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>
#endif

namespace rb {
namespace {

constexpr std::uintmax_t kMaxCartridgeBytes = 1024ULL * 1024ULL * 1024ULL;

void set_error(std::string* error, const std::string& message) {
    if (error) *error = message;
}

#if defined(_WIN32)
std::string windows_error(const char* operation) {
    return std::string(operation) + " failed (Windows error " + std::to_string(GetLastError()) + ")";
}
#else
std::string system_error(const char* operation) {
    return std::string(operation) + ": " + std::generic_category().message(errno);
}
#endif

} // namespace

std::optional<MerkleVault> load_vault_file(const std::filesystem::path& path, std::string* error) {
    if (error) error->clear();
    std::error_code ec;
    const auto size = std::filesystem::file_size(path, ec);
    if (ec) {
        set_error(error, "cannot stat vault file: " + ec.message());
        return std::nullopt;
    }
    if (size > kMaxCartridgeBytes || size > std::numeric_limits<std::size_t>::max()) {
        set_error(error, "vault file exceeds 1 GiB read limit");
        return std::nullopt;
    }

    std::ifstream input(path, std::ios::binary);
    if (!input) {
        set_error(error, "cannot open vault file for reading");
        return std::nullopt;
    }
    std::vector<std::uint8_t> bytes(static_cast<std::size_t>(size));
    if (!bytes.empty()) {
        input.read(reinterpret_cast<char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
        if (!input || static_cast<std::size_t>(input.gcount()) != bytes.size()) {
            set_error(error, "short or failed read from vault file");
            return std::nullopt;
        }
    }
    char extra = 0;
    if (input.get(extra)) {
        set_error(error, "vault file changed while it was being read");
        return std::nullopt;
    }
    if (!input.eof()) {
        set_error(error, "failed while checking end of vault file");
        return std::nullopt;
    }
    auto vault = MerkleVault::deserialize(bytes);
    if (!vault) {
        set_error(error, "invalid, unsupported, or corrupted .rbn cartridge");
        return std::nullopt;
    }
    return vault;
}

bool save_vault_file_atomic(const MerkleVault& vault, const std::filesystem::path& path,
                            std::string* error, bool replace_existing) {
    if (error) error->clear();
    if (!vault.verify()) {
        set_error(error, "refusing to save an invalid vault");
        return false;
    }
    const auto bytes = vault.serialize();
    if (bytes.empty()) {
        set_error(error, "vault serialization failed");
        return false;
    }
    if (bytes.size() > kMaxCartridgeBytes) {
        set_error(error, "serialized vault exceeds 1 GiB storage limit");
        return false;
    }
    if (path.empty() || path.filename().empty()) {
        set_error(error, "vault destination must name a file");
        return false;
    }
    std::error_code cleanup_error;

#if defined(_WIN32)
    static volatile LONG sequence = 0;
    std::filesystem::path temporary;
    HANDLE file = INVALID_HANDLE_VALUE;
    for (unsigned attempt = 0; attempt < 32 && file == INVALID_HANDLE_VALUE; ++attempt) {
        const auto suffix = std::to_wstring(GetCurrentProcessId()) + L"." +
                            std::to_wstring(InterlockedIncrement(&sequence));
        temporary = path;
        temporary += L".tmp." + suffix;
        file = CreateFileW(temporary.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW,
                           FILE_ATTRIBUTE_NORMAL, nullptr);
        if (file == INVALID_HANDLE_VALUE && GetLastError() != ERROR_FILE_EXISTS &&
            GetLastError() != ERROR_ALREADY_EXISTS) {
            set_error(error, windows_error("creating vault temporary file"));
            return false;
        }
    }
    if (file == INVALID_HANDLE_VALUE) {
        set_error(error, "could not allocate a unique vault temporary file");
        return false;
    }
    std::size_t offset = 0;
    while (offset < bytes.size()) {
        const auto chunk = static_cast<DWORD>(std::min<std::size_t>(bytes.size() - offset, MAXDWORD));
        DWORD written = 0;
        if (!WriteFile(file, bytes.data() + offset, chunk, &written, nullptr) || written == 0) {
            set_error(error, windows_error("writing vault temporary file"));
            CloseHandle(file);
            DeleteFileW(temporary.c_str());
            return false;
        }
        offset += written;
    }
    if (!FlushFileBuffers(file)) {
        set_error(error, windows_error("flushing vault temporary file"));
        CloseHandle(file);
        DeleteFileW(temporary.c_str());
        return false;
    }
    if (!CloseHandle(file)) {
        set_error(error, windows_error("closing vault temporary file"));
        DeleteFileW(temporary.c_str());
        return false;
    }
    const DWORD move_flags = MOVEFILE_WRITE_THROUGH |
                             (replace_existing ? MOVEFILE_REPLACE_EXISTING : 0U);
    if (!MoveFileExW(temporary.c_str(), path.c_str(), move_flags)) {
        set_error(error, windows_error("atomically installing vault file"));
        DeleteFileW(temporary.c_str());
        return false;
    }
#else
    auto temporary_template = (path.parent_path() / (path.filename().string() + ".tmp.XXXXXX")).string();
    std::vector<char> name(temporary_template.begin(), temporary_template.end());
    name.push_back('\0');
    const int fd = mkstemp(name.data());
    if (fd < 0) {
        set_error(error, system_error("creating vault temporary file"));
        return false;
    }
    const std::filesystem::path temporary(name.data());
    std::size_t offset = 0;
    while (offset < bytes.size()) {
        const auto remaining = bytes.size() - offset;
        const auto chunk = std::min<std::size_t>(remaining, static_cast<std::size_t>(std::numeric_limits<ssize_t>::max()));
        const ssize_t written = ::write(fd, bytes.data() + offset, chunk);
        if (written < 0 && errno == EINTR) continue;
        if (written <= 0) {
            set_error(error, system_error("writing vault temporary file"));
            ::close(fd);
            std::filesystem::remove(temporary, cleanup_error);
            return false;
        }
        offset += static_cast<std::size_t>(written);
    }
    if (::fsync(fd) != 0) {
        set_error(error, system_error("flushing vault temporary file"));
        ::close(fd);
        std::filesystem::remove(temporary, cleanup_error);
        return false;
    }
    if (::close(fd) != 0) {
        set_error(error, system_error("closing vault temporary file"));
        std::filesystem::remove(temporary, cleanup_error);
        return false;
    }
    if (replace_existing) {
        if (::rename(temporary.c_str(), path.c_str()) != 0) {
            set_error(error, system_error("atomically replacing vault file"));
            std::filesystem::remove(temporary, cleanup_error);
            return false;
        }
    } else {
        if (::link(temporary.c_str(), path.c_str()) != 0) {
            set_error(error, system_error("atomically creating vault file without replacement"));
            std::filesystem::remove(temporary, cleanup_error);
            return false;
        }
        if (::unlink(temporary.c_str()) != 0) {
            set_error(error, system_error("removing vault temporary link"));
            return false;
        }
    }
    const auto parent = path.parent_path().empty() ? std::filesystem::path(".") : path.parent_path();
    const int directory_fd = ::open(parent.c_str(), O_RDONLY | O_DIRECTORY);
    if (directory_fd < 0) {
        set_error(error, system_error("opening vault directory for durability"));
        return false;
    }
    const int sync_result = ::fsync(directory_fd);
    const int sync_errno = errno;
    ::close(directory_fd);
    if (sync_result != 0) {
        errno = sync_errno;
        set_error(error, system_error("flushing vault directory"));
        return false;
    }
#endif
    return true;
}

} // namespace rb
