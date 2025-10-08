use assert_cmd::Command;
use predicates::prelude::*;
use serde_json::Value;
use std::path::PathBuf;

fn fixture_dir() -> PathBuf {
    PathBuf::from(env!("CARGO_MANIFEST_DIR"))
        .join("..")
        .join("testdata")
}

#[test]
fn reports_matches_including_nested_files() {
    let output = Command::cargo_bin("dirgrep")
        .expect("binary exists")
        .arg(fixture_dir())
        .arg("ERROR")
        .assert()
        .success()
        .get_output()
        .stdout
        .clone();

    let json: Value = serde_json::from_slice(&output).expect("valid json");
    let total = json
        .get("total_matches")
        .and_then(Value::as_u64)
        .expect("total matches present");
    assert_eq!(total, 3);

    let files = json
        .get("files")
        .and_then(Value::as_array)
        .expect("files array present");

    let example = files
        .iter()
        .find(|entry| entry.get("path") == Some(&Value::from("example.txt")))
        .expect("example.txt included");
    assert_eq!(example.get("matches").and_then(Value::as_u64), Some(2));
}

#[test]
fn fails_when_needle_is_empty() {
    Command::cargo_bin("dirgrep")
        .expect("binary exists")
        .arg(fixture_dir())
        .arg("")
        .assert()
        .failure()
        .stderr(predicate::str::contains("needle must not be empty"));
}
