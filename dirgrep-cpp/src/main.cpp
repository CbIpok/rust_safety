// CLI front-end for the C++ build. Parsing is entirely manual here, which mirrors the kind
// of boilerplate Rust's `clap` derive eliminates. Any missing branch will throw at runtime,
// whereas the Rust binary fails to compile if arguments are mis-specified.

#include <dirgrep/search.hpp>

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

// Argument parsing walks raw argv, so the onus is on us to detect duplicates or missing
// values. In Rust the derive macro validates these invariants automatically.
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

}  // namespace

int main(int argc, char** argv) {
    try {
        auto options = parse_args(argc, argv);
        auto result = dirgrep::search(options.root, options.needle, std::cerr);

        nlohmann::json files = nlohmann::json::array();
        for (const auto& entry : result.files) {
            files.push_back({{"path", entry.path}, {"matches", entry.matches}});
        }

        nlohmann::json output = {{"files", std::move(files)},
                                  {"total_matches", result.total_matches}};

        if (options.pretty) {
            std::cout << output.dump(2) << std::endl;
        } else {
            std::cout << output.dump() << std::endl;
        }
    } catch (const std::exception& ex) {
        print_usage(argv[0]);
        std::cerr << "error: " << ex.what() << std::endl;
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}
