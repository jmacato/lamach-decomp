//! Readable names of symbols and source files. The machine code keeps the names with addresses.

use crate::layout::{hex, tsv};
use std::collections::BTreeMap;
use std::fmt::Write as _;
use std::fs;
use std::path::{Path, PathBuf};
use std::sync::OnceLock;

const SYMBOLS: &str = "config/symbols";
const HEADER: &str = "build/names.h";

/// Rows `<symbol> <name>` of all tables in `config/symbols`. A symbol is `fn_`, `dat_` or `src_` with an address.
pub fn rows(root: &Path) -> Vec<(String, String)> {
    let list = fs::read_dir(root.join(SYMBOLS)).unwrap().flatten();
    let mut list: Vec<PathBuf> = list.map(|e| e.path()).collect();
    list.retain(|p| p.extension().is_some_and(|e| e == "tsv"));
    list.sort();
    let rows = list.iter().flat_map(|p| tsv(p));
    rows.map(|r| (r[0].clone(), r[1].clone())).collect()
}

/// Names of the source files, which one run reads one time.
fn files(root: &Path) -> &'static BTreeMap<u32, String> {
    static FILES: OnceLock<BTreeMap<u32, String>> = OnceLock::new();
    FILES.get_or_init(|| {
        let rows = rows(root).into_iter();
        rows.filter_map(|(s, n)| Some((hex(s.strip_prefix("src_")?), n)))
            .collect()
    })
}

/// Path of the source in `src/main` or `src/data` that starts at an address.
pub fn source(root: &Path, dir: &str, a: u32) -> PathBuf {
    let named = target(root, dir, a);
    if named.exists() {
        return named;
    }
    root.join(format!("src/{dir}/{a:08X}.c"))
}

/// Path of a new source at an address: with its name in `config/symbols`, or with the address.
pub fn target(root: &Path, dir: &str, a: u32) -> PathBuf {
    let name = files(root).get(&a).cloned();
    let name = name.unwrap_or_else(|| format!("{a:08X}"));
    root.join(format!("src/{dir}/{name}.c"))
}

/// Address and name of a source, for a message.
pub fn label(root: &Path, a: u32) -> String {
    let name = files(root).get(&a);
    name.map_or(format!("{a:08X}"), |n| format!("{a:08X} {n}"))
}

/// Address of a source. `word` is the name of its file without `.c`, or the address.
pub fn address(root: &Path, word: &str) -> Result<u32, String> {
    let named = files(root).iter().find(|(_, n)| *n == word);
    let plain = u32::from_str_radix(word, 16).ok();
    let found = named.map(|(a, _)| *a);
    found
        .or(plain.filter(|_| word.len() == 8))
        .ok_or_else(|| format!("{SYMBOLS} has no source with the name {word}"))
}

/// Addresses of all sources in `src/main` or `src/data`.
pub fn sources(root: &Path, dir: &str) -> Vec<u32> {
    let known = files(root).iter().map(|(a, n)| (n.as_str(), *a));
    let known: BTreeMap<&str, u32> = known.collect();
    let list = fs::read_dir(root.join("src").join(dir));
    let address = |e: fs::DirEntry| {
        let file = e.file_name().into_string().ok()?;
        let name = file.strip_suffix(".c")?;
        let plain = || {
            u32::from_str_radix(name, 16)
                .ok()
                .filter(|_| name.len() == 8)
        };
        let found = known.get(name).copied().or_else(plain);
        Some(found.unwrap_or_else(|| panic!("src/{dir}/{file} has no row in {SYMBOLS}")))
    };
    let list = list.into_iter().flatten().flatten();
    let mut list: Vec<u32> = list.filter_map(address).collect();
    list.sort_unstable();
    list
}

/// Readable name of each symbol, and the symbol.
pub struct Names(BTreeMap<String, String>);

impl Names {
    pub fn load(root: &Path) -> Names {
        Names::of(rows(root))
    }

    /// Names of source files are not words of the C text.
    fn of(rows: Vec<(String, String)>) -> Names {
        let rows = rows.into_iter().filter(|(s, _)| !s.starts_with("src_"));
        Names(rows.map(|(s, n)| (n, s)).collect())
    }

    /// Replaces the readable names in C text. Strings, comments and `#include` lines stay the same.
    pub fn plain(&self, text: &str) -> String {
        let word = |c: char| c.is_ascii_alphanumeric() || c == '_';
        let mut out = String::with_capacity(text.len());
        let mut rest = text;
        while let Some(c) = rest.chars().next() {
            let n = match c {
                '"' | '\'' => literal(rest, c),
                '/' if rest.starts_with("/*") => rest.find("*/").map_or(rest.len(), |p| p + 2),
                '#' if rest.starts_with("#include") => rest.find('\n').unwrap_or(rest.len()),
                _ if word(c) => {
                    let n = rest.find(|c| !word(c)).unwrap_or(rest.len());
                    out += self.0.get(&rest[..n]).map_or(&rest[..n], String::as_str);
                    rest = &rest[n..];
                    continue;
                }
                _ => c.len_utf8(),
            };
            out += &rest[..n];
            rest = &rest[n..];
        }
        out
    }
}

/// Length of a string or a character constant with its quotes.
pub fn literal(text: &str, quote: char) -> usize {
    let mut escaped = false;
    for (i, c) in text.char_indices().skip(1) {
        if c == quote && !escaped {
            return i + 1;
        }
        escaped = c == '\\' && !escaped;
    }
    text.len()
}

/// Symbols of functions and variables with their readable names.
pub type Known = BTreeMap<String, String>;

pub fn known(root: &Path) -> Known {
    let rows = rows(root).into_iter();
    rows.filter(|(s, _)| !s.starts_with("src_")).collect()
}

/// C text with the readable names, also in the comments. Strings stay the same, because `__asm__("...")` needs a symbol.
pub fn readable(names: &Known, text: &str) -> String {
    let word = |c: char| c.is_ascii_alphanumeric() || c == '_';
    let mut out = String::with_capacity(text.len());
    let mut rest = text;
    let mut comment = false;
    while let Some(c) = rest.chars().next() {
        let mut part = "";
        let n = if word(c) {
            let n = rest.find(|c| !word(c)).unwrap_or(rest.len());
            part = names.get(&rest[..n]).map_or("", String::as_str);
            n
        } else if rest.starts_with(if comment { "*/" } else { "/*" }) {
            comment = !comment;
            2
        } else if !comment && matches!(c, '"' | '\'') {
            literal(rest, c)
        } else {
            c.len_utf8()
        };
        out += if part.is_empty() { &rest[..n] } else { part };
        rest = &rest[n..];
    }
    out
}

/// Writes `build/names.h`, which gives each readable name in the headers its symbol.
pub fn write(root: &Path) -> Result<(), String> {
    let mut text = String::new();
    let mut seen: BTreeMap<String, String> = BTreeMap::new();
    for (symbol, name) in rows(root) {
        let address = ["fn_", "dat_", "src_"]
            .iter()
            .find_map(|p| symbol.strip_prefix(p));
        if address.is_none_or(|a| a.len() != 8) {
            return Err(format!("{SYMBOLS}: {symbol} is not a symbol"));
        }
        if symbol.starts_with("src_") {
            continue;
        }
        for key in [&symbol, &name] {
            if let Some(old) = seen.insert(key.clone(), symbol.clone()) {
                return Err(format!(
                    "{SYMBOLS}: {key} is in the rows {old} and {symbol}"
                ));
            }
        }
        let _ = writeln!(text, "#define {name} {symbol}");
    }
    let path = root.join(HEADER);
    if fs::read_to_string(&path).ok().as_ref() != Some(&text) {
        fs::write(path, text).map_err(|e| e.to_string())?;
    }
    Ok(())
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn replaces_names_in_code_only() {
        let names = Names::of(vec![
            ("fn_00017C8C".into(), "enemy_draw".into()),
            ("src_00017C8C".into(), "enemy".into()),
        ]);
        assert_eq!(
            names.plain("#include \"enemy_draw.h\"\nenemy_draw(enemy, \"enemy_draw \\\" x\"); /* enemy_draw */ enemy_draw2;"),
            "#include \"enemy_draw.h\"\nfn_00017C8C(enemy, \"enemy_draw \\\" x\"); /* enemy_draw */ enemy_draw2;"
        );
    }

    #[test]
    fn puts_names_in_code_and_comments() {
        let names = BTreeMap::from([("dat_00001234".to_string(), "coin_state".to_string())]);
        assert_eq!(
            readable(
                &names,
                "/* dat_00001234's */ dat_00001234 = '\\''; int x __asm__(\"dat_00001234\"); dat_00001234_2;"
            ),
            "/* coin_state's */ coin_state = '\\''; int x __asm__(\"dat_00001234\"); dat_00001234_2;"
        );
    }
}
