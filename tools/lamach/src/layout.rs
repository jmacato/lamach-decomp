//! Reads the layout config and tiles each code range into functions.

use crate::ppc::Flow;
use crate::rom::{BOOT_END, BOOT_START, Rom, TEXT_END};
use crate::walk::{Func, Table, walk};
use std::collections::{BTreeMap, BTreeSet};
use std::fs;
use std::path::Path;

pub struct Range {
    pub start: u32,
    pub end: u32,
    pub kind: String,
}

pub struct Layout {
    pub ranges: Vec<Range>,
    pub extents: BTreeMap<u32, u32>,
}

pub const IMAGES: [(&str, u32, u32); 2] = [("main", 0, TEXT_END), ("boot", BOOT_START, BOOT_END)];

pub fn tsv(path: &Path) -> Vec<Vec<String>> {
    let text = fs::read_to_string(path).unwrap_or_else(|e| panic!("{}: {e}", path.display()));
    text.lines()
        .filter(|l| !l.starts_with('#') && !l.trim().is_empty())
        .map(|l| l.split('\t').map(str::to_string).collect())
        .collect()
}

pub fn hex(s: &str) -> u32 {
    u32::from_str_radix(s, 16).unwrap_or_else(|_| panic!("bad address {s}"))
}

impl Layout {
    pub fn load(root: &Path) -> Layout {
        let ranges = tsv(&root.join("config/ppc-layout.tsv"))
            .into_iter()
            .map(|r| Range {
                start: hex(&r[0]),
                end: hex(&r[1]),
                kind: r[2].clone(),
            })
            .collect();
        let extents = tsv(&root.join("config/ppc-extents.tsv"))
            .into_iter()
            .map(|r| (hex(&r[0]), hex(&r[1])))
            .collect();
        Layout { ranges, extents }
    }

    /// Maximal code ranges between the listed non-code ranges.
    pub fn code(&self, start: u32, end: u32) -> Vec<(u32, u32)> {
        let mut out = Vec::new();
        let mut at = start;
        for r in self
            .ranges
            .iter()
            .filter(|r| r.start >= start && r.end <= end)
        {
            assert!(
                r.start >= at,
                "ranges overlap or are out of order at {:08X}",
                r.start
            );
            if r.start > at {
                out.push((at, r.start));
            }
            at = r.end;
        }
        if at < end {
            out.push((at, end));
        }
        out
    }
}

/// Sources that hold several functions: the start and the end of each.
pub type Files = BTreeMap<u32, u32>;

pub fn files(root: &Path) -> Files {
    let rows = tsv(&root.join("config/files.tsv"));
    rows.iter().map(|r| (hex(&r[0]), hex(&r[1]))).collect()
}

/// True when a source that holds several functions covers this address.
pub fn covered(files: &Files, a: u32) -> bool {
    files.range(..=a).next_back().is_some_and(|f| a < *f.1)
}

/// Rows of `config/files.tsv` that do not hold whole functions, or that overlap.
pub fn file_problems(corpus: &Corpus, files: &Files) -> Vec<String> {
    let mut problems = Vec::new();
    let mut last = 0;
    for (&start, &end) in files {
        let mut check = |ok: bool, text: &str| {
            if !ok {
                problems.push(format!("config/files.tsv: {start:08X} {text}"));
            }
        };
        let tail = corpus.funcs.range(..end).next_back();
        check(corpus.funcs.contains_key(&start), "is not a function start");
        check(
            tail.is_some_and(|f| f.1.end == end),
            "has no function end at its end",
        );
        check(start >= last && end > start, "overlaps the row before it");
        last = end;
    }
    problems
}

pub struct Corpus {
    pub funcs: BTreeMap<u32, Func>,
    /// Entries that another function falls into, with the function that owns them.
    pub alternates: BTreeMap<u32, u32>,
    pub problems: Vec<String>,
}

impl Corpus {
    pub fn owner(&self, a: u32) -> Option<&Func> {
        self.funcs
            .range(..=a)
            .next_back()
            .map(|(_, f)| f)
            .filter(|f| a < f.end)
    }
}

/// Tables of absolute code pointers, listed as data with the instruction that indexes them.
fn pointer_table(rom: &Rom, layout: &Layout) -> Vec<Table> {
    layout
        .ranges
        .iter()
        .filter(|r| r.kind == "pointers")
        .map(|r| Table {
            addr: r.start,
            targets: (r.start..r.end)
                .step_by(4)
                .map(|a| rom.word(a).unwrap())
                .collect(),
            relative: false,
            bound: None,
        })
        .collect()
}

pub fn tile(rom: &Rom, layout: &Layout) -> Corpus {
    let none = BTreeMap::new();
    let mut starts: BTreeSet<u32> = pointer_table(rom, layout)
        .into_iter()
        .flat_map(|t| t.targets)
        .collect();
    let mut inside: BTreeSet<u32> = BTreeSet::new();
    loop {
        let mut funcs = BTreeMap::new();
        let mut problems = Vec::new();
        let mut merged = false;
        for (_, lo, hi) in IMAGES {
            for (a, b) in layout.code(lo, hi) {
                let mut pc = a;
                while pc < b {
                    let mut f = walk(rom, pc, b, &starts, &none);
                    if let Some(&e) = layout.extents.get(&pc) {
                        f.end = e;
                    }
                    for &e in &f.falls_into {
                        starts.remove(&e);
                        merged |= inside.insert(e);
                    }
                    if f.end == pc {
                        problems.push(format!("{pc:08X} does not decode"));
                        f.end = pc + 4;
                    }
                    pc = f.end;
                    funcs.insert(f.start, f);
                }
            }
        }
        if merged {
            continue;
        }
        let mut wanted: BTreeSet<u32> = funcs
            .values()
            .flat_map(|f| f.calls.iter().copied())
            .collect();
        wanted.extend(starts.iter().copied());
        let grew: Vec<u32> = wanted
            .iter()
            .copied()
            .filter(|t| !funcs.contains_key(t) && !inside.contains(t) && !starts.contains(t))
            .collect();
        if grew.is_empty() {
            let mut c = Corpus {
                funcs,
                alternates: BTreeMap::new(),
                problems,
            };
            let tails: BTreeSet<u32> = c
                .funcs
                .values()
                .flat_map(|f| f.tails.iter().copied())
                .collect();
            for t in wanted.iter().chain(&tails).chain(&inside).copied() {
                if !c.funcs.contains_key(&t) {
                    match c.owner(t).filter(|f| f.insns.contains_key(&t)) {
                        Some(f) => {
                            let s = f.start;
                            c.alternates.insert(t, s);
                        }
                        None => c
                            .problems
                            .push(format!("entry {t:08X} is not in any function")),
                    }
                }
            }
            check(&mut c, layout);
            return c;
        }
        starts.extend(grew);
    }
}

fn check(c: &mut Corpus, layout: &Layout) {
    let mut p = Vec::new();
    for f in c.funcs.values() {
        let s = f.start;
        if !f.bad.is_empty() {
            p.push(format!(
                "{s:08X} runs into words that do not decode: {:08X?}",
                f.bad
            ));
        }
        if !layout.extents.contains_key(&s) {
            for h in f.holes() {
                p.push(format!(
                    "{s:08X} has an unreached range {:08X}-{:08X}",
                    h.0, h.1
                ));
            }
        }
        for j in &f.indirect_jumps {
            p.push(format!("{s:08X} has a jump at {j:08X} with no known table"));
        }
        for t in &f.tables {
            if t.bound != Some(t.targets.len()) {
                p.push(format!(
                    "{s:08X} table {:08X} has {} entries, compare says {:?}",
                    t.addr,
                    t.targets.len(),
                    t.bound
                ));
            }
        }
        let frames = f
            .insns
            .values()
            .filter(|i| i.word & 0xFFFF_8000 == 0x9421_8000)
            .count();
        if frames > 1 {
            p.push(format!("{s:08X} has {frames} stack frames"));
        }
        let Some(last) = f.insns.values().next_back() else {
            continue;
        };
        let open = matches!(
            last.flow(),
            Flow::Next | Flow::Call(_) | Flow::CallIndirect | Flow::Branch(_) | Flow::ReturnIf
        );
        if open && !layout.extents.contains_key(&s) {
            p.push(format!(
                "{s:08X} ends with an open path at {:08X}",
                last.addr
            ));
        }
    }
    let mut at = IMAGES.map(|(_, lo, hi)| (lo, hi)).to_vec();
    let mut pieces: Vec<(u32, u32)> = c.funcs.values().map(|f| (f.start, f.end)).collect();
    pieces.extend(layout.ranges.iter().map(|r| (r.start, r.end)));
    pieces.sort_unstable();
    for (a, b) in pieces {
        match at.iter_mut().find(|(lo, hi)| (*lo..*hi).contains(&a)) {
            Some(slot) if slot.0 == a => slot.0 = b,
            Some(slot) => p.push(format!(
                "gap or overlap at {a:08X}, expected {:08X}",
                slot.0
            )),
            None => p.push(format!("piece {a:08X} is outside the images")),
        }
    }
    p.extend(
        at.iter()
            .filter(|(lo, hi)| lo != hi)
            .map(|(lo, hi)| format!("image stops at {lo:08X}, not {hi:08X}")),
    );
    c.problems.extend(p);
}
