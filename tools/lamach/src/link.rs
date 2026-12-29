//! Links all compiled sources, the handwritten code and the remaining data into one image, and compares it with the ROM.

use crate::World;
use crate::assets;
use crate::compile::{self, parallel};
use crate::copies;
use crate::data::{RANGES, Unit, gaps, units};
use crate::names;
use crate::rom::{Rom, TEXT_END};
use std::collections::{BTreeMap, BTreeSet};
use std::fmt::Write;
use std::fs;
use std::path::{Path, PathBuf};
use std::process::Command;

const TOOLS: &str = "build/toolchain/powerpc-eabi/bin/powerpc-eabi";

fn call(root: &Path, tool: &str, args: &[String]) -> Result<String, String> {
    let out = Command::new(root.join(format!("{TOOLS}-{tool}")))
        .args(args)
        .current_dir(root)
        .output()
        .map_err(|e| e.to_string())?;
    if out.status.success() {
        Ok(String::from_utf8_lossy(&out.stdout).into_owned())
    } else {
        Err(String::from_utf8_lossy(&out.stderr).into_owned())
    }
}

/// Data that no source defines, as raw words with a label for each variable.
fn raw(rom: &Rom, from: u32, to: u32, names: &BTreeSet<u32>) -> String {
    let mut out = String::new();
    let mut at = from;
    while at < to {
        if names.contains(&at) {
            let _ = writeln!(out, "\t.globl dat_{at:08X}\ndat_{at:08X}:");
        }
        let next = names.range(at + 1..).next().map_or(to, |&n| n.min(to));
        let stop = next.min(at + 16);
        let o = Rom::offset(at).unwrap();
        let bytes = &rom.crom[o..o + (stop - at) as usize];
        let list: Vec<String> = bytes.iter().map(|b| format!("0x{b:02X}")).collect();
        let _ = writeln!(out, "\t.byte {}", list.join(","));
        at = stop;
    }
    out
}

/// Puts `lines` in front of the variable or constant with this label.
fn insert(text: &str, label: &str, lines: &str) -> Option<String> {
    let all: Vec<&str> = text.lines().collect();
    let mut at = all
        .iter()
        .position(|l| l.strip_suffix(':').is_some_and(|x| x == label))?;
    let lead = ["align", "globl", "type", "size", "section"];
    while at > 0
        && all[at - 1]
            .trim_start()
            .strip_prefix('.')
            .is_some_and(|l| lead.iter().any(|d| l.starts_with(d)))
    {
        at -= 1;
    }
    Some(format!(
        "{}\n{lines}{}\n",
        all[..at].join("\n"),
        all[at..].join("\n")
    ))
}

struct Part {
    address: u32,
    end: u32,
    section: &'static str,
    object: String,
    /// The source, for a message.
    source: String,
}

/// The parts of a source, and the ranges of raw data that it now holds.
type Built = (Vec<Part>, Vec<(u32, u32)>);

/// Local and global labels of an object: section name and offset.
pub fn labels(root: &Path, object: &str) -> Result<BTreeMap<(String, u32), String>, String> {
    let text = call(root, "objdump", &["-t".into(), object.into()])?;
    Ok(text
        .lines()
        .filter_map(|l| {
            let f: Vec<&str> = l.split_whitespace().collect();
            let offset = u32::from_str_radix(f.first()?, 16).ok()?;
            let k = f.iter().position(|x| x.starts_with('.'))?;
            let name = *f.last()?;
            (!name.starts_with(".rodata") && !name.starts_with(".data") && f.len() > k + 1)
                .then(|| ((f[k].to_string(), offset), name.to_string()))
        })
        .collect())
}

fn build(w: &World, root: &Path, u: &Unit, names: &BTreeSet<u32>) -> Result<Built, String> {
    let mut text =
        fs::read_to_string(root.join(format!("{}.s", u.stem))).map_err(|e| e.to_string())?;
    let kind = if u.code { "" } else { "table_" };
    let stem = format!("build/link/{kind}{:08X}", u.start);
    let object = format!("{stem}.o");
    let source = names::label(root, u.start);
    let assemble = |text: &str, keep: bool| {
        fs::write(root.join(format!("{stem}.s")), text).unwrap();
        let mut args: Vec<String> = ["-mregnames", "-m603"].map(String::from).into();
        if keep {
            args.push("-L".into());
        }
        args.extend([format!("{stem}.s"), "-o".into(), object.clone()]);
        call(root, "as", &args).map(|_| ())
    };
    let mut parts = Vec::new();
    if u.code {
        parts.push(Part {
            address: u.start,
            end: w.source_end(u.start),
            section: ".text",
            object: object.clone(),
            source: source.clone(),
        });
    }
    let mut filled = Vec::new();
    let several = u
        .pieces
        .iter()
        .enumerate()
        .any(|(k, p)| k > 0 && u.pieces[k - 1].section == p.section);
    let mut leads: BTreeMap<&str, u32> = BTreeMap::new();
    assemble(&text, true)?;
    let labels = labels(root, &object)?;
    if several {
        for (k, p) in u.pieces.iter().enumerate().skip(1) {
            let last = &u.pieces[k - 1];
            if last.section != p.section {
                continue;
            }
            let from = last.address + last.size;
            let label = labels
                .get(&(p.section.clone(), p.offset))
                .ok_or_else(|| format!("{:08X}: no label at {:X}", u.start, p.offset))?;
            if p.address < from {
                let name = names::readable(&names::known(root), label);
                return Err(format!(
                    "{source}: {name} is at {:08X}, but the data in front of it in the source ends at {from:08X}",
                    p.address
                ));
            }
            let align = [8, 4, 2]
                .into_iter()
                .find(|n| from.is_multiple_of(*n))
                .unwrap_or(1);
            let lines = format!(
                "\t.section {}\n\t.balign {align}\n{}",
                p.section,
                raw(&w.rom, from, p.address, names)
            );
            text = insert(&text, label, &lines)
                .ok_or_else(|| format!("{:08X}: no {label} in the assembly", u.start))?;
            filled.push((from, p.address));
        }
    }
    for (name, _, _) in RANGES {
        let Some(p) = u.pieces.iter().find(|p| p.section == name) else {
            continue;
        };
        let lead = p.address % p.align;
        let label = labels.get(&(name.to_string(), 0));
        if lead > 0 {
            let label = label.ok_or_else(|| format!("{:08X}: no first label", u.start))?;
            let from = p.address - lead;
            let lines = format!("\t.section {name}\n{}", raw(&w.rom, from, p.address, names));
            text = insert(&text, label, &lines)
                .ok_or_else(|| format!("{:08X}: no {label} in the assembly", u.start))?;
            filled.push((from, p.address));
            leads.insert(name, lead);
        }
    }
    assemble(&text, false)?;
    for (name, _, _) in RANGES {
        let mut mine = u.pieces.iter().filter(|p| p.section == name);
        if let Some(first) = mine.next() {
            let last = mine.next_back().unwrap_or(first);
            parts.push(Part {
                address: first.address - leads.get(name).unwrap_or(&0),
                end: last.address + last.size,
                section: name,
                object: object.clone(),
                source: source.clone(),
            });
        }
    }
    Ok((parts, filled))
}

/// Removes the ranges in `filled` from the ranges in `free`.
fn rest(free: &[(u32, u32, &'static str)], filled: &[(u32, u32)]) -> Vec<(u32, u32, &'static str)> {
    let mut out = Vec::new();
    for &(from, to, section) in free {
        let mut at = from;
        let mut cuts: Vec<_> = filled.iter().filter(|f| f.0 < to && f.1 > from).collect();
        cuts.sort();
        for &&(s, e) in &cuts {
            if s > at {
                out.push((at, s, section));
            }
            at = at.max(e);
        }
        if at < to {
            out.push((at, to, section));
        }
    }
    out
}

/// `link`: true when the image of all sources is equal to the ROM.
pub fn link(w: &World, root: &Path) -> bool {
    let dir = root.join("build/link");
    fs::create_dir_all(&dir).unwrap();
    if !compile::verify(w, root) {
        println!("`./lamach match <source>` prints the instructions that differ.");
        return false;
    }
    if !copies::copies(w, root) {
        return false;
    }
    let mut problems = Vec::new();
    let units: Vec<Unit> = units(w, root)
        .into_iter()
        .filter_map(|u| u.map_err(|e| problems.push(e)).ok())
        .collect();
    let defined: BTreeSet<u32> = units
        .iter()
        .flat_map(|u| u.defines.iter().copied())
        .collect();
    let names: BTreeSet<u32> = units
        .iter()
        .flat_map(|u| u.uses.iter().map(|x| x.0))
        .filter(|a| !defined.contains(a))
        .collect();
    let free = gaps(&w.rom, &units);
    let mut parts: Vec<Part> = Vec::new();
    let mut filled: Vec<(u32, u32)> = Vec::new();
    for r in parallel(units.iter().collect(), &|u| build(w, root, u, &names)) {
        match r {
            Ok((p, f)) => {
                parts.extend(p);
                filled.extend(f);
            }
            Err(e) => problems.push(e),
        }
    }
    let net = root.join("build/m68k/net/program.bin");
    if fs::copy(net, root.join("build/net.bin")).is_err() {
        problems.push("no network program: run `./lamach link68`".to_string());
    }
    let funcs = w.corpus.funcs.values();
    let funcs = funcs.filter(|f| f.start < TEXT_END && w.is_handwritten(f.start));
    let ranges = w.layout.ranges.iter().filter(|r| r.start < TEXT_END);
    let split: Vec<(u32, u32)> = funcs
        .map(|f| (f.start, f.end))
        .chain(ranges.map(|r| (r.start, r.end)))
        .collect();
    for r in parallel(split, &|(start, end)| split_part(root, start, end)) {
        match r {
            Ok(p) => parts.push(p),
            Err(e) => problems.push(e),
        }
    }
    let mut data = 0;
    for &(from, to, _) in &free {
        data += to - from;
    }
    for (from, to, section) in rest(&free, &filled) {
        let stem = format!("build/link/data_{from:08X}");
        let text = format!("\t.section {section}\n{}", raw(&w.rom, from, to, &names));
        fs::write(root.join(format!("{stem}.s")), text).unwrap();
        let args = [format!("{stem}.s"), "-o".into(), format!("{stem}.o")];
        if let Err(e) = call(root, "as", &args) {
            problems.push(e);
        }
        parts.push(Part {
            address: from,
            end: to,
            section,
            object: format!("{stem}.o"),
            source: format!("{from:08X} from the ROM"),
        });
    }
    parts.sort_by_key(|p| (p.address, p.end));
    let mut script = String::new();
    match missing(root, &parts) {
        Ok(list) => {
            for name in list {
                let _ = writeln!(script, "{name} = 0x{};", &name[4..]);
            }
        }
        Err(e) => problems.push(e),
    }
    for r in crate::layout::tsv(&root.join("config/names.tsv")) {
        let _ = writeln!(script, "{} = 0x{};", r[0], r[1]);
    }
    let _ = writeln!(script, "SECTIONS {{");
    for (name, from, to) in [(".text", 0, TEXT_END)].into_iter().chain(RANGES) {
        let _ = writeln!(script, "{name} 0x{from:08X} : {{");
        for p in parts.iter().filter(|p| p.section == name) {
            let _ = writeln!(
                script,
                ". = 0x{:08X} - 0x{from:08X}; {}({name})",
                p.address, p.object
            );
        }
        let _ = writeln!(script, ". = 0x{to:08X} - 0x{from:08X};\n}}");
    }
    let _ = writeln!(script, "/DISCARD/ : {{ *(*) }}\n}}");
    fs::write(root.join("build/link.ld"), script).unwrap();
    let args = ["-T", "build/link.ld", "-e", "0", "-o", "build/link.elf"].map(String::from);
    if problems.is_empty()
        && let Err(e) = call(root, "ld", &args)
    {
        problems.extend(e.lines().take(40).map(String::from));
    }
    if problems.is_empty() {
        let known = names::known(root);
        let variables: BTreeSet<u32> = units
            .iter()
            .flat_map(|u| u.defines.iter().copied())
            .collect();
        for (name, from, to) in [(".text", 0, TEXT_END)].into_iter().chain(RANGES) {
            let file: PathBuf = root.join(format!("build/link{name}.bin"));
            let args = ["-O", "binary", "-j", name, "build/link.elf"].map(String::from);
            let mut args = args.to_vec();
            args.push(file.to_string_lossy().into_owned());
            if let Err(e) = call(root, "objcopy", &args) {
                problems.push(e);
                continue;
            }
            let ours = fs::read(&file).unwrap();
            let o = Rom::offset(from).unwrap();
            let theirs = &w.rom.crom[o..o + (to - from) as usize];
            if ours.len() != theirs.len() {
                problems.push(format!("{name} has {} bytes", ours.len()));
            }
            let wrong: BTreeSet<u32> = (0..ours.len().min(theirs.len()))
                .filter(|&k| ours[k] != theirs[k])
                .map(|k| from + k as u32)
                .collect();
            for p in parts.iter().filter(|p| p.section == name) {
                let mine = wrong.range(p.address..p.end.max(p.address));
                if let Some(&first) = mine.clone().next() {
                    let place = variables.range(..=first).next_back();
                    let place = place.filter(|v| **v >= p.address).map(|v| {
                        let name = names::readable(&known, &format!("dat_{v:08X}"));
                        format!(" ({name} + {})", first - v)
                    });
                    problems.push(format!(
                        "{}: {} bytes differ, first at {first:08X}{}",
                        p.source,
                        mine.count(),
                        place.unwrap_or_default()
                    ));
                }
            }
            println!(
                "{name}: {} of {} bytes equal",
                theirs.len() - wrong.len(),
                theirs.len()
            );
        }
    }
    let total: u32 = RANGES.iter().map(|r| r.2 - r.1).sum();
    let tables = assets::total(root);
    println!(
        "data: {} of {total} bytes are C, {tables} are tables that the build writes as C, {data} have no source",
        total - data - tables
    );
    if data > 0 {
        for (from, to, name) in &free {
            problems.push(format!(
                "no source has the bytes from {from:08X} to {to:08X} of {name}"
            ));
        }
    }
    for p in problems.iter().take(60) {
        println!("{p}");
    }
    problems.is_empty()
}

/// Variables that an object uses and no object defines.
fn missing(root: &Path, parts: &[Part]) -> Result<BTreeSet<String>, String> {
    let objects: BTreeSet<&String> = parts.iter().map(|p| &p.object).collect();
    let mut args = vec!["-g".to_string()];
    args.extend(objects.into_iter().cloned());
    let text = call(root, "nm", &args)?;
    let mut used = BTreeSet::new();
    let mut defined = BTreeSet::new();
    for l in text.lines() {
        let f: Vec<&str> = l.split_whitespace().collect();
        match f[..] {
            ["U", name] if name.starts_with("dat_") => drop(used.insert(name.to_string())),
            [_, _, name] => drop(defined.insert(name.to_string())),
            _ => {}
        }
    }
    Ok(used.difference(&defined).cloned().collect())
}

/// Assembles one file of the split code.
fn split_part(root: &Path, start: u32, end: u32) -> Result<Part, String> {
    let object = format!("build/link/asm_{start:08X}.o");
    let source = format!("asm/main/{start:08X}.s");
    let args = ["-mregnames", "-m603", &source, "-o", &object].map(String::from);
    call(root, "as", &args)?;
    Ok(Part {
        address: start,
        end,
        section: ".text",
        object,
        source,
    })
}
