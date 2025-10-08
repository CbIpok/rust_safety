#include <dirgrep_safe/search.hpp>

#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <string>
#include <string_view>

#include <nlohmann/json.hpp>

namespace {
struct Options {
    std::filesystem::path root;
    std::string needle;
    bool pretty{false};
};

void print_usage(const char* prog) {
    std::cerr << "Usage: " << prog << " [--pretty] <root_dir> <needle>\n";
}

Options parse_args(int argc, char** argv) {
    Options options;

    for (int i = 1; i < argc; ++i) {
        std::string_view arg(argv[i]);
        if (arg == "--pretty") {
            options.pretty = true;
            continue;
        }

        if (options.root.empty()) {
            options.root = std::filesystem::path(arg);
        } else if (options.needle.empty()) {
            options.needle = std::string(arg);
        } else {
            throw std::runtime_error("too many positional arguments");
        }
    }

    if (options.root.empty() || options.needle.empty()) {
        throw std::runtime_error("expected <root_dir> and <needle>");
    }

    return options;
}

nlohmann::json diagnostics_to_json(const std::vector<dirgrep_safe::Diagnostic>& diagnostics) {
    nlohmann::json out = nlohmann::json::array();
    out.reserve(diagnostics.size());
    for (const auto& diag : diagnostics) {
        nlohmann::json entry{{"severity", diag.severity == dirgrep_safe::Severity::Error ? "error" : "warning"},
                             {"message", diag.message}};
        if (diag.path) {
            entry["path"] = diag.path->generic_string();
        }
        out.push_back(std::move(entry));
    }
    return out;
}

}  // namespace

int main(int argc, char** argv) {
    try {
        auto options = parse_args(argc, argv);
        auto report = dirgrep_safe::search(options.root, options.needle);

        nlohmann::json files = nlohmann::json::array();
        files.reserve(report.files.size());
        for (const auto& entry : report.files) {
            files.push_back({{"path", entry.path.generic_string()},
                             {"matches", entry.matches}});
        }

        nlohmann::json output = {
            {"success", report.success},
            {"files", std::move(files)},
            {"total_matches", report.total_matches},
            {"diagnostics", diagnostics_to_json(report.diagnostics)},
        };

        if (!report.success) {
            output["exit_code"] = 1;
        }

        if (options.pretty) {
            std::cout << output.dump(2) << std::endl;
        } else {
            std::cout << output.dump() << std::endl;
        }

        return report.success ? EXIT_SUCCESS : EXIT_FAILURE;
    } catch (const std::exception& ex) {
        print_usage(argv[0]);
        std::cerr << "error: " << ex.what() << std::endl;
        return EXIT_FAILURE;
    }
}
