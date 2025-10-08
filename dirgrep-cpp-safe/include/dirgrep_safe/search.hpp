#pragma once

#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace dirgrep_safe {

struct FileMatch {
    std::filesystem::path path;
    std::uint64_t matches{0};
};

enum class Severity { Warning, Error };

struct Diagnostic {
    Severity severity{Severity::Warning};
    std::string message;
    std::optional<std::filesystem::path> path;
};

struct SearchReport {
    std::vector<FileMatch> files;
    std::uint64_t total_matches{0};
    std::vector<Diagnostic> diagnostics;
    bool success{true};
};

// Return a detailed report instead of depending on stderr logging. Any fatal error sets
// `success` to false and records a Diagnostic with Severity::Error.
SearchReport search(const std::filesystem::path& root, std::string_view needle);

}  // namespace dirgrep_safe
