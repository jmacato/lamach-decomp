//! Checks that use something outside the walker: GNU objdump and scans of every ROM.

use crate::World;
use crate::layout::{IMAGES, tsv};
use crate::m68k;
use crate::ppc::Flow;
use crate::rom::{self, CROM_BASE, Rom, swap16};
use crate::split::objdump68;
use std::collections::{BTreeMap, BTreeSet};
use std::path::Path;
use std::process::Command;
use std::thread;

fn last_hex(text: &str) -> Option<u32> {
    u32::from_str_radix(text.rsplit("0x").next()?.trim(), 16).ok()
}

pub fn decode(w: &World, root: &Path) -> Vec<String> {
    let mut problems = Vec::new();
    for (name, lo, hi) in IMAGES {
        let base = if name == "main" { 0 } else { CROM_BASE };
        let out = Command::new(root.join("build/toolchain/powerpc-eabi/bin/powerpc-eabi-objdump"))
            .args(["-D", "-z", "-b", "binary", "-m", "powerpc:603", "-EB"])
            .args([
                format!("--adjust-vma={base}"),
                format!("--start-address={lo}"),
                format!("--stop-address={hi}"),
                "rom/crom.bin".into(),
            ])
            .output()
            .unwrap();
        let text = String::from_utf8(out.stdout).unwrap();
        let mut theirs: BTreeMap<u32, &str> = BTreeMap::new();
        for l in text.lines() {
            let mut p = l.splitn(3, '\t');
            let addr = p
                .next()
                .and_then(|x| u32::from_str_radix(x.trim().trim_end_matches(':'), 16).ok());
            if let (Some(a), Some(_), Some(t)) = (addr, p.next(), p.next()) {
                theirs.insert(a, t);
            }
        }
        let mut count = 0;
        for i in w
            .corpus
            .funcs
            .range(lo..hi)
            .flat_map(|(_, f)| f.insns.values())
        {
            count += 1;
            let Some(&t) = theirs.get(&i.addr) else {
                problems.push(format!("{:08X} is missing from objdump", i.addr));
                continue;
            };
            let mnemonic = t.split_whitespace().next().unwrap_or("");
            if mnemonic.starts_with('.') {
                problems.push(format!(
                    "{:08X} is not an instruction for objdump: {t}",
                    i.addr
                ));
            }
            let branch = mnemonic.starts_with('b') || mnemonic == "rfi";
            if branch != (i.flow() != Flow::Next) {
                problems.push(format!("{:08X} has another flow in objdump: {t}", i.addr));
            }
            if let Some(target) = i.target().filter(|&v| last_hex(t) != Some(v)) {
                problems.push(format!(
                    "{:08X} goes to {target:08X}, objdump says {t}",
                    i.addr
                ));
            }
        }
        println!("{name}: {count} instructions compared with objdump");
    }
    for i in &w.m68k {
        let mut count = 0;
        for f in i.funcs.values() {
            let mut at = f.start;
            while at < f.end {
                let Some((&a, _)) = i.program.insns.range(at..f.end).next() else {
                    break;
                };
                let mut b = a;
                while let Some(x) = i.program.insns.get(&b).filter(|_| b < f.end) {
                    b += x.len;
                }
                for l in objdump68(root, i, a, b) {
                    count += 1;
                    let ours = i.program.insns.get(&l.addr);
                    if l.text.starts_with('.') || ours.map(|x| x.len) != Some(l.len) {
                        problems.push(format!("{}: {:06X} differs: {}", i.name, l.addr, l.text));
                        continue;
                    }
                    let target = match ours.unwrap().flow {
                        m68k::Flow::Call(t) | m68k::Flow::Jump(t) | m68k::Flow::Branch(t) => t,
                        _ => continue,
                    };
                    if last_hex(l.text.trim_end_matches(')')) != Some(target) {
                        problems.push(format!(
                            "{}: {:06X} goes to {target:06X}, objdump says {}",
                            i.name, l.addr, l.text
                        ));
                    }
                }
                at = b;
            }
        }
        println!("{}: {count} instructions compared with objdump", i.name);
        if count != i.program.insns.len() {
            problems.push(format!(
                "{}: {} instructions claimed",
                i.name,
                i.program.insns.len()
            ));
        }
    }
    problems
}

fn halves(data: &[u8]) -> impl Iterator<Item = u16> + '_ {
    data.as_chunks::<2>()
        .0
        .iter()
        .map(|c| u16::from_be_bytes(*c))
}

/// Offsets of relative 68000 calls whose target comes directly after a return. Pixel data has
/// words that look like returns (4E73 is a gray), but its calls do not land behind them.
fn calls68(data: &[u8]) -> Vec<usize> {
    let words: Vec<u16> = halves(data).collect();
    let mut out = Vec::new();
    for (k, _) in words
        .iter()
        .enumerate()
        .filter(|(_, w)| matches!(w, 0x6100 | 0x4EBA))
    {
        let Some(&d) = words.get(k + 1) else { continue };
        let t = (k as i64 + 1) * 2 + i64::from(d as i16);
        let behind = usize::try_from(t / 2 - 1).ok().and_then(|p| words.get(p));
        if t % 2 == 0 && d != 0 && matches!(behind, Some(0x4E75 | 0x4E73)) {
            out.push(k * 2);
        }
    }
    out
}

/// Pairs of 16-bit lanes that hold both `blr` and `mflr r0` at one halfword order.
fn lanes_ppc(group: &[(u32, Vec<u8>)]) -> Vec<String> {
    let lanes: Vec<Vec<u16>> = group.iter().map(|(_, d)| halves(d).collect()).collect();
    let mut out = Vec::new();
    for swap in [false, true] {
        let fix = |v: u16| if swap { v.swap_bytes() } else { v };
        for (x, a) in lanes.iter().enumerate() {
            let find = |want: u16| {
                a.iter()
                    .enumerate()
                    .filter(move |(_, v)| fix(**v) == want)
                    .map(|(k, _)| k)
            };
            let (returns, saves): (Vec<usize>, Vec<usize>) =
                (find(0x4E80).collect(), find(0x7C08).collect());
            for (y, b) in lanes.iter().enumerate() {
                for step in [0, 1] {
                    let count = |at: &[usize], want: u16| {
                        at.iter()
                            .filter(|k| b.get(**k + step).is_some_and(|v| fix(*v) == want))
                            .count()
                    };
                    let (r, s) = (count(&returns, 0x0020), count(&saves, 0x02A6));
                    if r > 0 && s > 0 {
                        out.push(format!(
                            "ROMs {} and {}: {r} blr and {s} mflr r0",
                            group[x].0, group[y].0
                        ));
                    }
                }
            }
        }
    }
    out
}

const DATA_GROUPS: [(&str, &[u32]); 5] = [
    ("banked CROM data", &[1, 2, 3, 4]),
    ("banked CROM data", &[5, 6, 7, 8]),
    ("banked CROM data", &[9, 10, 11, 12]),
    ("sound samples", &[22, 23, 24, 25]),
    (
        "video ROM",
        &[
            26, 27, 28, 29, 30, 31, 32, 33, 34, 35, 36, 37, 38, 39, 40, 41,
        ],
    ),
];

pub fn census(w: &World, root: &Path) -> Vec<String> {
    let mut problems = Vec::new();
    let set = tsv(&root.join("config/roms.tsv"));
    let mut seen: BTreeSet<u32> = BTreeSet::from([17, 18, 19, 20, 21]);
    println!("program ROMs 17-20: PowerPC program, boot code, and the network program");
    println!("program ROM 21: sound program");

    let results: Result<Vec<_>, String> = thread::scope(|s| {
        let jobs: Vec<_> = DATA_GROUPS
            .iter()
            .map(|(_, list)| {
                s.spawn(move || {
                    let roms = list.iter().map(|&n| Ok((n, rom::read(root, n)?)));
                    let roms: Vec<(u32, Vec<u8>)> = roms.collect::<Result<_, String>>()?;
                    let mut hits: Vec<String> = Vec::new();
                    for (n, d) in &roms {
                        for (order, calls) in
                            [("as stored", calls68(d)), ("swapped", calls68(&swap16(d)))]
                        {
                            if calls.len() >= 4 {
                                hits.push(format!(
                                    "ROM {n} {order} has {} calls to 68000 functions",
                                    calls.len()
                                ));
                            }
                        }
                    }
                    let sizes: Vec<u32> = roms.iter().map(|(_, d)| d.len() as u32).collect();
                    Ok((lanes_ppc(&roms), hits, sizes))
                })
            })
            .collect();
        jobs.into_iter().map(|j| j.join().unwrap()).collect()
    });
    let results = match results {
        Ok(results) => results,
        Err(e) => return vec![e],
    };
    for ((kind, list), (returns, hits, sizes)) in DATA_GROUPS.iter().zip(results) {
        seen.extend(list.iter());
        let bytes: u32 = sizes.iter().sum();
        let (first, last) = (list[0], list[list.len() - 1]);
        println!(
            "data ROMs {first}-{last}: {kind}, {bytes} bytes, {} lane pairs with PowerPC code, {} ROMs with 68000 code",
            returns.len(),
            hits.len()
        );
        problems.extend(returns);
        problems.extend(hits);
    }
    println!(
        "{} files in the set, {} accounted for",
        set.len(),
        seen.len()
    );
    let found: BTreeSet<u32> = set.iter().filter_map(|r| r[0].parse().ok()).collect();
    if found != seen || set.len() != seen.len() {
        problems.push(format!("the set holds {found:?}"));
    }

    let code: BTreeSet<usize> = w
        .corpus
        .funcs
        .values()
        .flat_map(|f| f.insns.keys())
        .filter_map(|&a| Rom::offset(a))
        .collect();
    for (what, want) in [
        ("blr", 0x4E80_0020u32),
        ("mflr r0", 0x7C08_02A6),
        ("mtlr r0", 0x7C08_03A6),
    ] {
        let at: Vec<usize> = w
            .rom
            .crom
            .as_chunks::<4>()
            .0
            .iter()
            .enumerate()
            .filter(|(_, c)| **c == want.to_be_bytes())
            .map(|(k, _)| k * 4)
            .collect();
        let outside: Vec<&usize> = at.iter().filter(|o| !code.contains(o)).collect();
        println!(
            "program image: {} words are {what}, {} outside the claimed code",
            at.len(),
            outside.len()
        );
        problems.extend(
            outside
                .iter()
                .map(|o| format!("{what} at image offset {o:X} is outside the known functions")),
        );
    }

    let sound = &w.m68k[0];
    let known = [("sound", 0..0x4000usize), ("program", 0xC2000..0xC6000)];
    for ((name, claimed), data) in known.iter().zip([&sound.bytes, &w.rom.crom]) {
        let hits = calls68(data);
        println!(
            "{name} image: {} relative calls to 68000 functions",
            hits.len()
        );
        if hits.is_empty() {
            problems.push(format!(
                "the 68000 scan does not find the known program in the {name} image"
            ));
        }
        problems.extend(
            hits.iter()
                .filter(|o| !claimed.contains(o))
                .map(|o| format!("{name} image has unclaimed 68000 code at {o:X}")),
        );
    }

    // The startup routine invalidates the cache once, before any other code runs.
    let caches = w
        .corpus
        .funcs
        .values()
        .flat_map(|f| f.insns.values())
        .filter(|i| i.name() == "icbi" && i.addr >= 0x100)
        .count();
    println!("instruction cache block invalidations after startup: {caches}");
    if caches > 0 {
        problems.push("the program can load code at run time".into());
    }
    problems
}
