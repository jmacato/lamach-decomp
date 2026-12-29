//! The two 68000 programs: layout config, walk, and tiling into functions.

use crate::layout::{Range, hex, tsv};
use crate::m68k::{Flow, Program, walk};
use std::collections::{BTreeMap, BTreeSet};
use std::fs;
use std::path::Path;

pub struct Func68 {
    pub start: u32,
    pub end: u32,
}

pub struct Image68 {
    pub name: &'static str,
    pub base: u32,
    pub bytes: Vec<u8>,
    pub program: Program,
    pub ranges: Vec<Range>,
    pub funcs: BTreeMap<u32, Func68>,
    pub vectors: BTreeSet<u32>,
    /// Halfword offset tables: address and entry count.
    pub offsets: Vec<(u32, u32)>,
    pub problems: Vec<String>,
}

impl Image68 {
    pub fn end(&self) -> u32 {
        self.base + self.bytes.len() as u32
    }

    pub fn slice(&self, a: u32, b: u32) -> &[u8] {
        &self.bytes[(a - self.base) as usize..(b - self.base) as usize]
    }

    pub fn owner(&self, a: u32) -> Option<&Func68> {
        self.funcs
            .range(..=a)
            .next_back()
            .map(|(_, f)| f)
            .filter(|f| a < f.end)
    }
}

fn half(bytes: &[u8], o: u32) -> Option<u16> {
    let o = o as usize;
    Some(u16::from_be_bytes([*bytes.get(o)?, *bytes.get(o + 1)?]))
}

pub fn load(root: &Path, name: &'static str) -> Image68 {
    let (file, base) = if name == "sound" {
        ("rom/sound.bin", crate::rom::SOUND_BASE)
    } else {
        ("rom/net68k.bin", 0)
    };
    let bytes = fs::read(root.join(file)).unwrap();
    let rows = |f: &str| -> Vec<Vec<String>> {
        tsv(&root.join(f))
            .into_iter()
            .filter(|r| r[0] == name)
            .map(|r| r[1..].to_vec())
            .collect()
    };
    let ranges: Vec<Range> = rows("config/m68k-layout.tsv")
        .into_iter()
        .map(|r| Range {
            start: hex(&r[0]),
            end: hex(&r[1]),
            kind: r[2].clone(),
        })
        .collect();
    let mut jumps = BTreeMap::new();
    let mut offsets = Vec::new();
    for r in rows("config/m68k-jumps.tsv") {
        let (jump, first, count) = (hex(&r[0]), hex(&r[1]), r[3].parse::<u32>().unwrap());
        let targets = match r[2].as_str() {
            "step2" => (0..count).map(|k| first + 2 * k).collect(),
            "step4" => (0..count).map(|k| first + 4 * k).collect(),
            _ => {
                offsets.push((first, count));
                (0..count)
                    .map(|k| first + u32::from(half(&bytes, first - base + 2 * k).unwrap()))
                    .collect()
            }
        };
        jumps.insert(jump, targets);
    }
    let end = base + bytes.len() as u32;
    let vectors: BTreeSet<u32> = (1..64)
        .map(|v| {
            u32::from(half(&bytes, v * 4).unwrap()) << 16
                | u32::from(half(&bytes, v * 4 + 2).unwrap())
        })
        .filter(|&v| v != 0 && (base..end).contains(&v))
        .collect();
    let extra: BTreeSet<u32> = rows("config/m68k-entries.tsv")
        .iter()
        .map(|r| hex(&r[0]))
        .collect();
    let entries: BTreeSet<u32> = vectors.union(&extra).copied().collect();
    let code = |a: u32| half(&bytes, a.checked_sub(base)?);
    let program = walk(&code, (base, end), &entries, &jumps);
    let mut problems = program.problems.clone();

    let mut funcs = BTreeMap::new();
    let starts: Vec<u32> = program.starts.iter().copied().collect();
    for (k, &s) in starts.iter().enumerate() {
        let next = starts.get(k + 1).copied().unwrap_or(end);
        match program.insns.range(s..next).next_back() {
            Some((_, last)) => {
                if !matches!(last.flow, Flow::Return | Flow::Jump(_) | Flow::JumpIndirect) {
                    let into = last.addr + last.len;
                    if into != next {
                        problems.push(format!(
                            "{s:06X} ends with an open path at {:06X}",
                            last.addr
                        ));
                    }
                }
                funcs.insert(
                    s,
                    Func68 {
                        start: s,
                        end: last.addr + last.len,
                    },
                );
            }
            None => problems.push(format!("{s:06X} has no instructions")),
        }
    }

    let mut pieces: Vec<(u32, u32)> = program
        .insns
        .values()
        .map(|i| (i.addr, i.addr + i.len))
        .collect();
    pieces.extend(ranges.iter().map(|r| (r.start, r.end)));
    pieces.sort_unstable();
    let mut at = base;
    for (a, b) in pieces {
        if a != at {
            problems.push(format!("gap or overlap at {a:06X}, expected {at:06X}"));
        }
        at = b;
    }
    if at != end {
        problems.push(format!("image stops at {at:06X}, not {end:06X}"));
    }
    for r in ranges.iter().filter(|r| r.kind == "pad") {
        if bytes[(r.start - base) as usize..(r.end - base) as usize]
            .iter()
            .any(|&b| b != 0)
        {
            problems.push(format!("padding at {:06X} is not zero", r.start));
        }
    }
    for i in program.insns.keys() {
        if !funcs
            .range(..=i)
            .next_back()
            .is_some_and(|(_, f)| *i < f.end)
        {
            problems.push(format!("instruction {i:06X} is before the first function"));
        }
    }
    Image68 {
        name,
        base,
        bytes,
        program,
        ranges,
        funcs,
        vectors,
        offsets,
        problems,
    }
}
