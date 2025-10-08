// Command-line entry point. `clap` derives robust parsing and validation, avoiding the
// hand-rolled argument loops we maintain in C++. Combined with `Result`, this keeps the
// Rust path free from unchecked states.

use std::path::PathBuf;

use anyhow::Result;
use clap::Parser;

use dirgrep::search;

#[derive(Parser, Debug)]
#[command(author, version, about = "Recursive directory grep with JSON output", long_about = None)]
struct Cli {
    /// Root directory to search
    root: PathBuf,
    /// Needle to look for inside files
    needle: String,
    /// Pretty-print JSON output
    #[arg(long)]
    pretty: bool,
}

fn main() {
    let cli = Cli::parse();
    if let Err(err) = run(cli) {
        eprintln!("error: {err:?}");
        std::process::exit(1);
    }
}

/// Thin wrapper so error handling stays in `main`—matching the Rust pattern of bubbling
/// problems upward, instead of the C++ approach that prints usage text in the catch block.
fn run(cli: Cli) -> Result<()> {
    let result = search(&cli.root, &cli.needle)?;

    if cli.pretty {
        println!("{}", serde_json::to_string_pretty(&result)?);
    } else {
        println!("{}", serde_json::to_string(&result)?);
    }

    Ok(())
}
