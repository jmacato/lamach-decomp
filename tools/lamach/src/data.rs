//! The initialized memory of the main program: which bytes the sources define, and what lies in the rest.

use crate::World;
use crate::compile::{Tools, parallel};
use crate::copies::pairs;
use crate::matching::{self, Piece};
use crate::names;
use crate::rom::{DATA_END, DATA_START, RODATA_END, Rom, TEXT_END};
use std::collections::BTreeSet;
use std::fs;
use std::path::Path;

pub const RANGES: [(&str, u32, u32); 2] = [
    (".rodata", TEXT_END, RODATA_END),
    (".data", DATA_START, DATA_END),
];

/// One compiled source: a file of `src/main`, the copy of one, or a file of `src/data` without code.
pub struct Unit {
    pub start: u32,
    /// Path of the work files without an extension.
    pub stem: String,
    pub code: bool,
    pub pieces: Vec<Piece>,
    /// Variables that the code uses, with the added offset.
    pub uses: BTreeSet<(u32, u32)>,
    /// Variables that the source defines.
    pub defines: Vec<u32>,
}

/// Addresses of the sources without code.
fn tables(root: &Path) -> Vec<u32> {
    fs::create_dir_all(root.join("build/data")).unwrap();
    names::sources(root, "data")
}

pub fn units(w: &World, root: &Path) -> Vec<Result<Unit, String>> {
    let tools = Tools::load(root);
    let sources = names::sources(root, "main").into_iter();
    let copies = pairs(w, root).into_iter().map(|p| (p.0, "copies"));
    let tables = tables(root).into_iter().map(|a| (a, "data"));
    let list = sources.map(|a| (a, "match")).chain(copies).chain(tables);
    let mut list: Vec<(u32, &str)> = list.collect();
    list.sort();
    parallel(list, &|(start, dir)| {
        let stem = format!("build/{dir}/{start:08X}");
        let code = dir != "data";
        let (object, end) = if code {
            let object = fs::read(root.join(format!("{stem}.o")));
            let object = object
                .map_err(|_| format!("no {stem}.o: run `./lamach match` and `./lamach copies`"))?;
            (object, w.source_end(start))
        } else {
            let text = fs::read_to_string(names::source(root, "data", start)).unwrap();
            (tools.compile(start, &text, &root.join(&stem))?, start)
        };
        let (pieces, used, defines) =
            matching::pieces(&w.rom, object, tools.names.clone(), start, end)
                .map_err(|e| format!("{start:08X}: {e}"))?;
        let address = |n: &str| u32::from_str_radix(n.strip_prefix("dat_")?.get(..8)?, 16).ok();
        let uses = used
            .iter()
            .filter_map(|s| Some((address(&s.name)?, s.addend)))
            .collect();
        Ok(Unit {
            start,
            stem,
            code,
            pieces,
            uses,
            defines,
        })
    })
}

/// Zero bytes in front of a file, which starts at a multiple of 4, or of 8 when it holds a double.
fn padding(rom: &Rom, from: u32, to: u32) -> bool {
    let zero = |a: u32| Rom::offset(a).is_some_and(|o| rom.crom[o] == 0);
    let gap = |n: u32| to - from < n && to.is_multiple_of(n);
    (gap(4) || gap(8)) && (from..to).all(zero)
}

/// Ranges of the initialized memory that no source defines.
pub fn gaps(rom: &Rom, units: &[Unit]) -> Vec<(u32, u32, &'static str)> {
    let mut spans: Vec<(u32, u32)> = units
        .iter()
        .flat_map(|u| &u.pieces)
        .map(|p| (p.address, p.address + p.size))
        .collect();
    spans.sort();
    let mut out = Vec::new();
    for (name, from, to) in RANGES {
        let mut at = from;
        let mine = spans.iter().filter(|s| s.0 < to && s.1 > from);
        for &(s, e) in mine.chain([&(to, to)]) {
            if s > at && !padding(rom, at, s) {
                out.push((at, s, name));
            }
            at = at.max(e);
        }
    }
    out
}
