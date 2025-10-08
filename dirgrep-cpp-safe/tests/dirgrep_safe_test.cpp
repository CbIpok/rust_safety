#include <gtest/gtest.h>

#include <algorithm>
#include <filesystem>

#include <dirgrep_safe/search.hpp>

namespace {
std::filesystem::path fixture_dir() {
    return std::filesystem::path(DIRGREP_SAFE_TESTDATA_PATH);
}
}  // namespace

TEST(SearchSafe, ReportsMatchesIncludingDiagnostics) {
    const auto root = fixture_dir();
    ASSERT_TRUE(std::filesystem::exists(root)) << root;

    auto report = dirgrep_safe::search(root, "ERROR");

    EXPECT_TRUE(report.success);
    EXPECT_EQ(report.total_matches, 3);

    const auto has_example = std::any_of(
        report.files.begin(), report.files.end(), [](const auto& entry) {
            return entry.path.generic_string() == "example.txt" && entry.matches == 2;
        });
    EXPECT_TRUE(has_example);
    EXPECT_TRUE(report.diagnostics.empty());
}

TEST(SearchSafe, CapturesPermissionAndMissingRootIssues) {
    auto report = dirgrep_safe::search("/path/that/does/not/exist", "ERROR");

    EXPECT_FALSE(report.success);
    ASSERT_FALSE(report.diagnostics.empty());
    EXPECT_EQ(report.diagnostics.front().severity, dirgrep_safe::Severity::Error);
}

TEST(SearchSafe, RejectsEmptyNeedle) {
    auto report = dirgrep_safe::search(fixture_dir(), "");
    EXPECT_FALSE(report.success);
    ASSERT_FALSE(report.diagnostics.empty());
    EXPECT_EQ(report.diagnostics.front().severity, dirgrep_safe::Severity::Error);
}
