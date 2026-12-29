//! Gives symbols, sources and assets another name in all files that use it.

use crate::names::{self, Known, readable};
use std::collections::BTreeSet;
use std::fs;
use std::path::{Path, PathBuf};

/// Files of a folder with this extension.
fn list(root: &Path, folder: &str, extension: &str) -> Vec<PathBuf> {
    let all = fs::read_dir(root.join(folder)).unwrap().flatten();
    let mut all: Vec<PathBuf> = all.map(|e| e.path()).collect();
    all.retain(|p| p.extension().is_some_and(|e| e == extension));
    all.sort();
    all
}

/// Changes each file with a function. Returns the number of files that changed.
fn change(files: &[PathBuf], new: &dyn Fn(&str) -> String) -> Result<usize, String> {
    let mut count = 0;
    for path in files {
        let error = |e: std::io::Error| format!("{}: {e}", path.display());
        let old = fs::read_to_string(path).map_err(error)?;
        let new = new(&old);
        if new != old {
            fs::write(path, new).map_err(error)?;
            count += 1;
        }
    }
    Ok(count)
}

/// Rows with another text in one column.
fn column(text: &str, column: usize, new: &dyn Fn(&str) -> Option<String>) -> String {
    let row = |line: &str| {
        let mut cells: Vec<String> = line.split('\t').map(str::to_string).collect();
        if let Some(cell) = cells.get(column).and_then(|c| new(c)) {
            cells[column] = cell;
        }
        cells.join("\t") + "\n"
    };
    text.lines().map(row).collect()
}

/// `rename <old> <new>` gives a name to a symbol in `config` and in all sources.
/// `rename sound|net <old> <new>` does it for a 68000 program.
pub fn command(root: &Path, args: &[String]) -> Result<(), String> {
    let known = names::known(root);
    match args {
        [image, old, new] if image == "sound" || image == "net" => rename68(root, image, old, new),
        [old, new] => rename(root, &known, old, new),
        _ => Err("rename takes the old name and the new name".into()),
    }
}

fn is_word(c: char) -> bool {
    c.is_ascii_alphanumeric() || c == '_'
}

fn check_name(name: &str) -> Result<(), String> {
    let good = !name.starts_with(|c: char| c.is_ascii_digit()) && name.chars().all(is_word);
    let good = good && !name.is_empty();
    good.then_some(()).ok_or(format!("{name} is not a name"))
}

fn rename68(root: &Path, image: &str, old: &str, new: &str) -> Result<(), String> {
    check_name(new)?;
    let table = [root.join(format!("config/symbols68/{image}.tsv"))];
    let start = if image == "sound" {
        "sound_"
    } else {
        "network_"
    };
    let mut sources = list(root, "include", "h");
    sources.retain(|p| p.file_name().unwrap().to_string_lossy().starts_with(start));
    sources.extend(list(root, &format!("src/{image}"), "c"));
    let has = |p: &PathBuf, name: &str| {
        let text = fs::read_to_string(p).unwrap();
        text.split(|c| !is_word(c)).any(|w| w == name)
    };
    if !has(&table[0], old) {
        return Err(format!("{} has no {old}", table[0].display()));
    }
    if table.iter().chain(&sources).any(|p| has(p, new)) {
        return Err(format!("{new} is in use"));
    }
    let words = Known::from([(old.to_string(), new.to_string())]);
    let count = change(&sources, &|t| readable(&words, t))?;
    if count == 0 {
        return Err(format!("no source has the word {old}"));
    }
    change(&table, &|t| {
        column(t, 1, &|cell| (cell == old).then(|| new.to_string()))
    })?;
    println!("{old} is now {new}: {count} sources");
    Ok(())
}

fn rename(root: &Path, known: &Known, old: &str, new: &str) -> Result<(), String> {
    check_name(new)?;
    let symbols = list(root, "config/symbols", "tsv");
    let assets = [root.join("config/banks.tsv")];
    let folders = [("src/main", "c"), ("src/data", "c"), ("include", "h")];
    let sources: Vec<PathBuf> = folders.iter().flat_map(|f| list(root, f.0, f.1)).collect();
    // A symbol without a name before has its row already.
    let row = format!("{old}\t{new}");
    let has_row = |p: &PathBuf| fs::read_to_string(p).unwrap().lines().any(|l| l == row);
    let named = symbols.iter().any(has_row);
    let is_row = |p: &PathBuf| {
        let text = fs::read_to_string(p).unwrap();
        text.lines().any(|l| l.split('\t').any(|cell| cell == old))
    };
    if !symbols.iter().chain(&assets).any(is_row) {
        return Err(format!("config/symbols and config/banks.tsv have no {old}"));
    }
    let mut used: BTreeSet<String> = BTreeSet::new();
    for path in &sources {
        let text = fs::read_to_string(path).unwrap();
        used.extend(
            text.split(|c| !is_word(c))
                .filter(|w| *w == old || *w == new)
                .map(String::from),
        );
    }
    let other = |r: &(String, String)| {
        r.1 == new && r.0 != old && r.0.starts_with("src_") == old.starts_with("src_")
    };
    let taken = names::rows(root).iter().any(other);
    if taken || !named && used.contains(new) {
        return Err(format!("{new} is in use"));
    }
    // A source without a name has the name of its address.
    let file = old.strip_prefix("src_").unwrap_or(old);
    let from = ["main", "data"].map(|d| root.join(format!("src/{d}/{file}.c")));
    let taken = |p: &PathBuf| p.exists() && p.with_file_name(format!("{new}.c")).exists();
    if from.iter().any(taken) {
        return Err(format!("a source with the name {new} exists"));
    }
    let equal = |cell: &str| (cell == old).then(|| new.to_string());
    // The name of the first part of a table with several assets ends with `_0`.
    let part = |cell: &str| match cell.strip_suffix("_0") {
        Some(name) if name == old => Some(format!("{new}_0")),
        _ => equal(cell),
    };
    let lists = change(&symbols, &|t| column(t, 1, &equal))?;
    let data = change(&assets, &|t| column(t, 4, &part))?;
    // The name of a source file alone is not a word of the C text.
    let mut count = 0;
    if named || data > 0 || known.values().any(|n| n == old) {
        let pair = |end: &str| (format!("{old}{end}"), format!("{new}{end}"));
        let words = Known::from([pair(""), pair("_size")]);
        count = change(&sources, &|t| readable(&words, t))?;
    }
    println!(
        "{old} is now {new}: {count} sources, {} lists",
        lists + data
    );
    for (folder, path) in ["main", "data"].iter().zip(&from).filter(|f| f.1.exists()) {
        let path_of = |name: &str| format!("src/{folder}/{name}.c");
        fs::rename(path, root.join(path_of(new))).map_err(|e| e.to_string())?;
        println!("{} is {}", path_of(file), path_of(new));
    }
    Ok(())
}
