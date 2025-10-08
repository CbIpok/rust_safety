// C++ implementation of the search logic. Compared to the Rust version we must manually
// guard every IO operation, track error codes, and rely on logging rather than the type
// system. Any missed branch can devolve into UB or resource leaks, highlighting why the
// Rust counterpart is safer by construction.

#include <dirgrep/search.hpp>

#include <fstream>
#include <stdexcept>
#include <string>
#include <string_view>

namespace dirgrep {
namespace {

// Path canonicalisation requires explicit error-code plumbing in C++; in Rust we defer to
// `strip_prefix` which panics only via Result and never leaves `relative` uninitialised.
std::string display_path(const std::filesystem::path& path,
                         const std::filesystem::path& root) {
    std::error_code ec;
    auto relative = std::filesystem::relative(path, root, ec);
    if (!ec && !relative.empty()) {
        return relative.generic_string();
    }
    return path.generic_string();
}

// Stateful substring scan; unlike Rust's iterator-based approach we do manual index math
// and must ensure `pos` is advanced to avoid infinite loops.
std::uint64_t count_substring(std::string_view text, std::string_view needle) {
    std::uint64_t count = 0;
    std::size_t pos = 0;
    while ((pos = text.find(needle, pos)) != std::string_view::npos) {
        ++count;
        pos += needle.size();
    }
    return count;
}

// The stream API can silently fail; we throw exceptions and rely on callers to catch them.
// Rust's borrow checker plus `Result` means the failure path is enforced at compile time.
std::uint64_t count_stream_matches(std::istream& stream,
                                   std::string_view needle) {
    std::uint64_t total = 0;
    std::string line;
    while (std::getline(stream, line)) {
        total += count_substring(line, needle);
    }
    if (!stream.eof() && stream.fail()) {
        throw std::runtime_error("failed to read file");
    }
    return total;
}

}  // namespace

SearchResult search(const std::filesystem::path& root,
                    const std::string& needle,
                    std::ostream& error_log) {
    if (needle.empty()) {
        throw std::invalid_argument("needle must not be empty");
    }

    std::error_code ec;
    if (!std::filesystem::exists(root, ec)) {
        throw std::runtime_error("root path does not exist");
    }

    SearchResult result{};

    std::filesystem::recursive_directory_iterator it(
        root, std::filesystem::directory_options::skip_permission_denied, ec);
    std::filesystem::recursive_directory_iterator end;

    for (; it != end; it.increment(ec)) {
        if (ec) {
            error_log << "walk error at " << it->path().generic_string() << ": "
                      << ec.message() << '\n';
            ec.clear();
            continue;
        }

        const auto& entry = *it;
        if (!entry.is_regular_file(ec)) {
            if (ec) {
                error_log << "is_regular_file failed for "
                          << entry.path().generic_string() << ": "
                          << ec.message() << '\n';
                ec.clear();
            }
            continue;
        }

        std::ifstream stream(entry.path(), std::ios::binary);
        if (!stream.is_open()) {
            error_log << "failed to open " << entry.path().generic_string()
                      << '\n';
            continue;
        }

        try {
            auto matches = count_stream_matches(stream, needle);
            if (matches > 0) {
                result.files.push_back(
                    FileMatch{display_path(entry.path(), root), matches});
                result.total_matches += matches;
            }
        } catch (const std::exception& ex) {
            error_log << "failed to scan " << entry.path().generic_string()
                      << ": " << ex.what() << '\n';
        }
    }

    return result;
}

}  // namespace dirgrep
