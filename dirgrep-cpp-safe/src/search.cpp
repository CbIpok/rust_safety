#include <dirgrep_safe/search.hpp>

#include <fstream>

namespace dirgrep_safe {
namespace {

Diagnostic make_diag(Severity severity, std::string message,
                     const std::optional<std::filesystem::path>& path = std::nullopt) {
    return Diagnostic{severity, std::move(message), path};
}

std::string path_to_string(const std::filesystem::path& path) {
    return path.generic_string();
}

std::uint64_t count_substring(std::string_view text, std::string_view needle) {
    if (needle.empty()) {
        return 0;
    }

    std::uint64_t count = 0;
    std::size_t pos = 0;
    while ((pos = text.find(needle, pos)) != std::string_view::npos) {
        ++count;
        pos += needle.size();
    }
    return count;
}

std::uint64_t count_matches_in_stream(std::ifstream& stream, std::string_view needle,
                                      std::vector<Diagnostic>& diagnostics,
                                      const std::filesystem::path& path) {
    std::uint64_t total = 0;
    std::string line;
    while (std::getline(stream, line)) {
        total += count_substring(line, needle);
    }

    if (!stream.eof() && stream.fail()) {
        diagnostics.push_back(make_diag(Severity::Warning,
                                        "failed to read file contents", path));
    }

    return total;
}

std::filesystem::path relative_to_root(const std::filesystem::path& path,
                                       const std::filesystem::path& root) {
    std::error_code ec;
    auto relative = std::filesystem::relative(path, root, ec);
    if (!ec && !relative.empty()) {
        return relative;
    }
    return path;
}

}  // namespace

SearchReport search(const std::filesystem::path& root, std::string_view needle) {
    SearchReport report{};

    if (needle.empty()) {
        report.success = false;
        report.diagnostics.push_back(
            make_diag(Severity::Error, "needle must not be empty"));
        return report;
    }

    std::error_code ec;
    if (!std::filesystem::exists(root, ec)) {
        report.success = false;
        report.diagnostics.push_back(
            make_diag(Severity::Error,
                      "root path does not exist: " + path_to_string(root)));
        return report;
    }

    if (!std::filesystem::is_directory(root, ec)) {
        report.success = false;
        report.diagnostics.push_back(
            make_diag(Severity::Error,
                      "root is not a directory: " + path_to_string(root)));
        return report;
    }

    std::filesystem::recursive_directory_iterator it(
        root, std::filesystem::directory_options::skip_permission_denied, ec);
    std::filesystem::recursive_directory_iterator end;

    for (; it != end; it.increment(ec)) {
        if (ec) {
            report.diagnostics.push_back(
                make_diag(Severity::Warning,
                          "directory traversal error: " + ec.message(), it->path()));
            ec.clear();
            continue;
        }

        const auto& entry = *it;
        std::error_code file_ec;
        if (!entry.is_regular_file(file_ec)) {
            if (file_ec) {
                report.diagnostics.push_back(
                    make_diag(Severity::Warning,
                              "failed to inspect file: " + file_ec.message(),
                              entry.path()));
            }
            continue;
        }

        std::ifstream stream(entry.path(), std::ios::binary);
        if (!stream.is_open()) {
            report.diagnostics.push_back(
                make_diag(Severity::Warning, "failed to open file", entry.path()));
            continue;
        }

        auto matches = count_matches_in_stream(stream, needle, report.diagnostics, entry.path());
        if (matches > 0) {
            report.files.push_back(FileMatch{relative_to_root(entry.path(), root), matches});
            report.total_matches += matches;
        }
    }

    return report;
}

}  // namespace dirgrep_safe
