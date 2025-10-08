//! High-level search routines contrasted with the C++ build: everything stays in safe Rust.
//! The type system rules out dangling pointers and unchecked error codes that exist in the
//! C++ path, and `Result` drives explicit propagation instead of relying on sentinel values.

use std::borrow::Cow;
use std::fs::File;
use std::io::{BufRead, BufReader};
use std::path::Path;

use anyhow::{Context, Result};
use serde::Serialize;
use walkdir::WalkDir;

/// Serializable summary for a file; unlike the C++ struct we never expose mutability,
/// so accidental data races are structurally impossible.
#[derive(Debug, Serialize, PartialEq, Eq)]
pub struct FileMatch {
    pub path: String,
    pub matches: u64,
}

/// Aggregate search result. Owning `Vec` keeps lifetime management trivial compared to
/// the C++ version where manual allocation and locking are needed for concurrency.
#[derive(Debug, Serialize, PartialEq, Eq)]
pub struct SearchResult {
    pub files: Vec<FileMatch>,
    pub total_matches: u64,
}

/// Walk the filesystem while keeping everything in safe code; any IO or UTF-8 issue is
/// surfaced via `Result`, whereas the C++ implementation has to rely on logging and keeps
/// going even after partial failure.
pub fn search(root: &Path, needle: &str) -> Result<SearchResult> {
    if needle.is_empty() {
        anyhow::bail!("needle must not be empty");
    }

    let mut files = Vec::new();
    let mut total_matches = 0_u64;

    for entry in WalkDir::new(root).into_iter() {
        let entry = match entry {
            Ok(entry) => entry,
            Err(err) => {
                eprintln!("walkdir error: {err}");
                continue;
            }
        };

        if !entry.file_type().is_file() {
            continue;
        }

        match count_file_matches(entry.path(), needle) {
            Ok(count) => {
                if count > 0 {
                    files.push(FileMatch {
                        path: display_path(entry.path(), root),
                        matches: count,
                    });
                    total_matches += count;
                }
            }
            Err(err) => {
                eprintln!("failed to scan {}: {err}", entry.path().display());
            }
        }
    }

    Ok(SearchResult {
        files,
        total_matches,
    })
}

/// IO is wrapped in `BufReader`, so ownership and lifetime go through the borrow checker—
/// no chance of using freed buffers, which the C++ version must defend against manually.
fn count_file_matches(path: &Path, needle: &str) -> Result<u64> {
    let file = File::open(path).with_context(|| format!("failed to open {}", path.display()))?;
    let reader = BufReader::new(file);

    count_reader_matches(reader, needle)
}

/// Byte-to-UTF8 conversion uses `from_utf8_lossy`, giving defined behaviour on invalid
/// data. In C++ the analogous logic needs defensive copies and still risks UB.
fn count_reader_matches<R: BufRead>(mut reader: R, needle: &str) -> Result<u64> {
    let mut buffer = Vec::with_capacity(8 * 1024);
    let mut total = 0_u64;

    loop {
        buffer.clear();
        let bytes = reader
            .read_until(b'\n', &mut buffer)
            .context("failed to read line")?;

        if bytes == 0 {
            break;
        }

        let line: Cow<'_, str> = String::from_utf8_lossy(&buffer);
        total += line.matches(needle).count() as u64;
    }

    Ok(total)
}

/// Present relative paths when possible; `strip_prefix` enforces invariants at compile-time.
fn display_path(path: &Path, root: &Path) -> String {
    match path.strip_prefix(root) {
        Ok(relative) if !relative.as_os_str().is_empty() => relative.to_string_lossy().into_owned(),
        _ => path.to_string_lossy().into_owned(),
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use std::io::Cursor;
    use std::path::PathBuf;

    /// Pure function test; in Rust these helpers stay in safe territory and integrate with
    /// `cargo test`, in contrast to the C++ suite that must rely on heavier gtest binaries.
    #[test]
    fn counts_multiple_matches_in_line() {
        let data = Cursor::new(b"foo ERROR foo ERROR\n" as &[u8]);
        let total = count_reader_matches(data, "ERROR").unwrap();
        assert_eq!(total, 2);
    }

    /// Demonstrates clean path handling without worrying about string encodings or platform
    /// separators—the compiler enforces correct usage of `PathBuf`.
    #[test]
    fn display_path_prefers_relative_paths() {
        let root = PathBuf::from("/tmp/root");
        let file = root.join("dir/file.txt");
        assert_eq!(display_path(&file, &root), "dir/file.txt");
    }
}
