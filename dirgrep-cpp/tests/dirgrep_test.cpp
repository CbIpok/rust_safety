#include <gtest/gtest.h>

#include <algorithm>
#include <filesystem>
#include <sstream>

#include <dirgrep/search.hpp>

namespace {
std::filesystem::path fixture_dir() {
    return std::filesystem::path(DIRGREP_TESTDATA_PATH);
}
}  // namespace

// Integration tests mirror the Rust assertions, but we have to boot the full gtest runtime,
// link against googletest, and manage streams by hand. Rust's `cargo test` wires all of this
// with far less ceremony and zero dynamic allocation surprises.
TEST(Search, ReportsMatchesIncludingNestedFiles) {
    std::ostringstream errors;
    const auto root = fixture_dir();
    ASSERT_TRUE(std::filesystem::exists(root)) << root;

    auto result = dirgrep::search(root, "ERROR", errors);

    EXPECT_EQ(result.total_matches, 3);
    ASSERT_FALSE(result.files.empty());

    const auto has_example = std::any_of(
        result.files.begin(), result.files.end(), [](const auto& entry) {
            return entry.path == "example.txt" && entry.matches == 2;
        });
    EXPECT_TRUE(has_example);
    EXPECT_TRUE(errors.str().empty());
}

// Throw-based error signalling; in Rust this is a `Result` that the compiler enforces, so
// downstream callers cannot forget to handle the failure.
TEST(Search, ThrowsOnEmptyNeedle) {
    std::ostringstream errors;
    EXPECT_THROW(dirgrep::search(fixture_dir(), "", errors), std::invalid_argument);
}
