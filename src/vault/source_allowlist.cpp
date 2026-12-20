#include "vault/source_allowlist.hpp"

#include <algorithm>
#include <fstream>
#include <limits>
#include <string_view>
#include <system_error>
#include <vector>

namespace rb {
namespace {

constexpr std::string_view kHeader = "RBAL1\n";
constexpr std::size_t kDigestHexBytes = 64;
constexpr std::size_t kMaxAllowlistBytes = 1024U * 1024U;
constexpr std::size_t kMaxEntries = 10000;

int hex_value(char value) {
    if (value >= '0' && value <= '9') return value - '0';
    if (value >= 'a' && value <= 'f') return value - 'a' + 10;
    return -1;
}

std::optional<Sha256Digest> parse_digest(std::string_view text) {
    if (text.size() != kDigestHexBytes) return std::nullopt;
    Sha256Digest digest{};
    for (std::size_t i = 0; i < digest.size(); ++i) {
        const int high = hex_value(text[i * 2]);
        const int low = hex_value(text[i * 2 + 1]);
        if (high < 0 || low < 0) return std::nullopt;
        digest[i] = static_cast<std::uint8_t>((high << 4) | low);
    }
    return digest;
}

void set_error(std::string* error, const std::string& message) {
    if (error) *error = message;
}

} // namespace

std::optional<SourceAllowlist> load_source_allowlist(const std::filesystem::path& path,
                                                      std::string* error) {
    if (error) error->clear();
    std::error_code ec;
    const auto size = std::filesystem::file_size(path, ec);
    if (ec) {
        set_error(error, "cannot stat source allowlist: " + ec.message());
        return std::nullopt;
    }
    if (size > kMaxAllowlistBytes || size > std::numeric_limits<std::size_t>::max()) {
        set_error(error, "source allowlist exceeds 1 MiB limit");
        return std::nullopt;
    }

    std::ifstream input(path, std::ios::binary);
    if (!input) {
        set_error(error, "cannot open source allowlist");
        return std::nullopt;
    }
    std::string contents(static_cast<std::size_t>(size), '\0');
    if (!contents.empty()) {
        input.read(contents.data(), static_cast<std::streamsize>(contents.size()));
        if (!input || static_cast<std::size_t>(input.gcount()) != contents.size()) {
            set_error(error, "short or failed read from source allowlist");
            return std::nullopt;
        }
    }
    char extra = 0;
    if (input.get(extra) || !input.eof()) {
        set_error(error, "source allowlist changed or failed during read");
        return std::nullopt;
    }
    if (!contents.starts_with(kHeader) || contents.empty() || contents.back() != '\n') {
        set_error(error, "source allowlist must start with RBAL1 and end each line with LF");
        return std::nullopt;
    }

    SourceAllowlist allowlist;
    std::size_t position = kHeader.size();
    std::optional<Sha256Digest> previous;
    while (position < contents.size()) {
        const auto newline = contents.find('\n', position);
        if (newline == std::string::npos || newline - position != kDigestHexBytes) {
            set_error(error, "each allowlist entry must be 64 lowercase hexadecimal characters");
            return std::nullopt;
        }
        auto digest = parse_digest(std::string_view(contents).substr(position, kDigestHexBytes));
        if (!digest) {
            set_error(error, "allowlist contains a non-canonical SHA-256 digest");
            return std::nullopt;
        }
        if (previous && !(*previous < *digest)) {
            set_error(error, "allowlist entries must be strictly sorted and unique");
            return std::nullopt;
        }
        allowlist.insert(*digest);
        if (allowlist.size() > kMaxEntries) {
            set_error(error, "source allowlist exceeds 10000 entries");
            return std::nullopt;
        }
        previous = *digest;
        position = newline + 1;
    }
    return allowlist;
}

bool is_source_allowlisted(const SourceAllowlist& allowlist, const Sha256Digest& payload_hash) {
    return allowlist.find(payload_hash) != allowlist.end();
}

} // namespace rb
