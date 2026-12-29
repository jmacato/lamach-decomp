//! Compiles the source of a first function with the addresses of each copy, and compares the result with the ROM.

use crate::World;
use crate::compile::{Row, Tools, compare_one, matched, parallel};
use crate::layout::{Files, covered, hex, tsv};
use crate::matching::{self, Symbol};
use crate::names;
use std::collections::{BTreeMap, HashSet};
use std::fs;
use std::path::Path;

fn has_source(root: &Path, a: u32) -> bool {
    names::source(root, "main", a).exists()
}

/// For each compiled function in `main`: itself if it has its own source, or the first equal function that has one.
pub fn origins(files: &Files, root: &Path) -> BTreeMap<u32, Option<u32>> {
    let own = |a: u32| has_source(root, a) && !files.contains_key(&a);
    let rows: Vec<(u32, u32)> = tsv(&root.join("config/functions.tsv"))
        .iter()
        .filter(|r| r[0] == "main" && r[4] != "asm")
        .map(|r| (hex(&r[1]), hex(if r[11] == "-" { &r[1] } else { &r[11] })))
        .collect();
    let mut origin: BTreeMap<u32, u32> = BTreeMap::new();
    for &(a, first) in rows.iter().filter(|r| own(r.0)) {
        origin.entry(first).or_insert(a);
    }
    let find = |a, first| {
        if own(a) {
            Some(a)
        } else {
            origin.get(&first).copied()
        }
    };
    rows.iter().map(|&(a, first)| (a, find(a, first))).collect()
}

/// Each compiled copy in `main`, with the function that has the source.
pub fn pairs(w: &World, root: &Path) -> Vec<(u32, u32)> {
    origins(&w.files, root)
        .into_iter()
        .filter(|p| !covered(&w.files, p.0))
        .filter_map(|(a, origin)| Some((a, origin.filter(|&o| o != a)?)))
        .collect()
}

/// Compiled functions that no source gives.
fn missing(w: &World, root: &Path) -> Vec<u32> {
    let given = |a: u32, origin: Option<u32>| {
        let file = w.files.range(..=a).next_back().filter(|f| a < *f.1);
        file.map_or(origin.is_some(), |f| has_source(root, *f.0))
    };
    let list = origins(&w.files, root).into_iter();
    list.filter(|&(a, o)| !given(a, o)).map(|p| p.0).collect()
}

/// Address of each symbol of the first function in the copy, read from the machine code of the copy.
pub fn addresses(
    w: &World,
    copy: u32,
    symbols: &[Symbol],
) -> Result<BTreeMap<String, u32>, String> {
    let owner = |at: u32| w.corpus.owner(at).unwrap();
    let mut out = BTreeMap::new();
    for s in symbols {
        let at = copy + (s.offset & !3);
        let value = match s.kind {
            10 | 11 => owner(at).insns.get(&at).and_then(|i| i.target()),
            4 => w.addrs[&owner(at).start].low.get(&at).copied(),
            _ => continue,
        }
        .ok_or(format!("no address at {at:08X} for {}", s.name))?
        .wrapping_sub(s.addend);
        let old = *out.entry(s.name.clone()).or_insert(value);
        if old != value {
            return Err(format!("{} is {old:08X} and {value:08X}", s.name));
        }
    }
    Ok(out)
}

/// C text with its headers in place of the `#include` lines, because a header can declare a symbol that the copy changes.
pub fn with_headers(root: &Path, text: &str) -> String {
    let mut out = String::with_capacity(text.len());
    for line in text.split_inclusive('\n') {
        let name = line.strip_prefix("#include \"");
        let name = name.and_then(|l| l.split('"').next());
        let header = name.and_then(|n| fs::read_to_string(root.join("include").join(n)).ok());
        match header {
            Some(h) => out += &with_headers(root, &h),
            None => out += line,
        }
    }
    out
}

/// C text without the declarations of symbols that `names` gives to other variables.
fn without_old(text: &str, names: &BTreeMap<String, u32>) -> String {
    let word = |c: char| c.is_ascii_alphanumeric() || c == '_';
    let kind = |n: &str| if n.starts_with("fn_") { "fn" } else { "dat" };
    let new = names.iter().map(|(n, a)| format!("{}_{a:08X}", kind(n)));
    let new: HashSet<String> = new.collect();
    let old = |w: &str| new.contains(w) && !names.contains_key(w);
    let keep = |l: &&str| !(l.starts_with("extern ") && l.split(|c| !word(c)).any(old));
    text.split_inclusive('\n').filter(keep).collect()
}

pub fn rename(text: &str, names: &BTreeMap<String, u32>) -> String {
    let word = |c: char| c.is_ascii_alphanumeric() || c == '_';
    let mut out = String::new();
    let mut rest = text;
    while let Some(p) = rest.find(word) {
        let n = rest[p..].find(|c| !word(c)).unwrap_or(rest.len() - p);
        let (head, name) = (&rest[..p], &rest[p..p + n]);
        out.push_str(head);
        match (names.get(name), name.split_once('_')) {
            (Some(a), Some((kind @ ("fn" | "dat"), _))) => out.push_str(&format!("{kind}_{a:08X}")),
            _ => out.push_str(name),
        }
        rest = &rest[p + n..];
    }
    out + rest
}

/// Proves the copies of all functions that have a source in `src/main`.
pub fn prove(w: &World, root: &Path) -> Vec<(u32, Row)> {
    let dir = root.join("build/copies");
    fs::create_dir_all(&dir).unwrap();
    let tools = Tools::load(root);
    let source = |a: u32| names::source(root, "main", a);
    let list = pairs(w, root);
    let proof = |copy: u32, first: u32| {
        let text = fs::read_to_string(source(first)).unwrap();
        tools.proof(w, copy, first, &text)
    };
    let (known, list): (Vec<_>, Vec<_>) = list.into_iter().partition(|&(copy, first)| {
        let stem = dir.join(format!("{copy:08X}"));
        let from = fs::read_to_string(stem.with_extension("from"));
        let same = from.is_ok_and(|t| fs::read_to_string(source(first)).unwrap() == t);
        same && stem.with_extension("o").exists() && tools.is_proven(&proof(copy, first))
    });
    let firsts: HashSet<u32> = list.iter().map(|p| p.1).collect();
    let firsts = parallel(firsts.into_iter().collect(), &|a| {
        let text = fs::read_to_string(source(a)).unwrap();
        let symbols = tools
            .compile(a, &text, &dir.join(format!("{a:08X}")))
            .and_then(|o| matching::symbols(o, tools.names.clone()));
        (a, (text, symbols))
    });
    let firsts: BTreeMap<u32, _> = firsts.into_iter().collect();
    let mut rows: Vec<(u32, Row)> = known
        .into_iter()
        .map(|(copy, first)| (first, matched(copy, w.source_end(copy))))
        .collect();
    rows.extend(parallel(list, &|(copy, first)| {
        let (text, symbols) = &firsts[&first];
        let end = w.source_end(copy);
        let names = symbols
            .as_ref()
            .map_err(String::clone)
            .and_then(|s| addresses(w, copy, s));
        let row = match names {
            Ok(mut names) => {
                names.insert(format!("fn_{first:08X}"), copy);
                let stem = dir.join(format!("{copy:08X}"));
                let text = tools.symbols.plain(&with_headers(root, text));
                let text = without_old(&text, &names);
                compare_one(w, &tools, copy, end, &rename(&text, &names), &stem)
            }
            Err(e) => Row {
                status: "error".into(),
                bad: (end - copy) as usize / 4,
                cause: e,
                ..matched(copy, end)
            },
        };
        if row.status == "match" {
            let _ = fs::write(dir.join(format!("{copy:08X}.from")), text);
            let _ = fs::write(proof(copy, first), "");
        }
        (first, row)
    }));
    rows
}

/// `copies`: true when each copy of a function with a source is equal to the ROM, and each function has a source.
pub fn copies(w: &World, root: &Path) -> bool {
    let rows = prove(w, root);
    let bad: Vec<_> = rows.iter().filter(|r| r.1.status != "match").collect();
    for (first, r) in &bad {
        println!(
            "{:08X}, copy of {}: {} {}/{} {}",
            r.start,
            names::label(root, *first),
            r.status,
            r.bad,
            r.lines,
            r.cause
        );
    }
    let missing = missing(w, root);
    for a in &missing {
        println!("{a:08X} has no source");
    }
    println!("{} of {} copies match", rows.len() - bad.len(), rows.len());
    bad.is_empty() && missing.is_empty()
}
