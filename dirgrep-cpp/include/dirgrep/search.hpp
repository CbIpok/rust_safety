#pragma once

#include <cstdint>
#include <filesystem>
#include <iosfwd>
#include <string>
#include <vector>

namespace dirgrep {

// Plain-old-data containers mirroring the Rust structs, but here we expose mutable fields
// and heap ownership manually. Without Rust's borrow checker, callers must discipline
// themselves to avoid aliasing bugs or data races.
struct FileMatch {
    std::string path;
    std::uint64_t matches;
};

// Aggregate search outcome. The C++ version owns raw std::vector instances; in the Rust
// build those lifetimes are enforced by the compiler, while here misuse can leak or race.
struct SearchResult {
    std::vector<FileMatch> files;
    std::uint64_t total_matches{0};
};

// Primary scanning API. We require callers to hand in an error log stream, unlike Rust's
// `Result` approach that guarantees propagation. Keeping the interface this low-level is
// the price of working without the language-level error channel.
SearchResult search(const std::filesystem::path& root,
                    const std::string& needle,
                    std::ostream& error_log);

}  // namespace dirgrep
