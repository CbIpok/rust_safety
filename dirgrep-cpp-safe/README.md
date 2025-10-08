# dirgrep-cpp-safe

This variant mirrors the Rust implementation more closely than the original C++ build:

- search() returns a SearchReport with diagnostics instead of mutating streams, matching Rust's explicit Result.
- Diagnostics carry severities and optional paths, so callers can handle warnings and errors deterministically.
- Filesystem traversal relies on std::error_code and never throws; missing or unreadable files become structured warnings.
- JSON output includes success and diagnostics, allowing tooling to detect partial failures without scraping stderr.

The original dirgrep-cpp binary still prints to stderr and uses exceptions for flow control. The dirgrep-cpp-safe version avoids both patterns, staying closer to Rust's safety model while remaining ISO C++20.
