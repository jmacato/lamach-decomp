//! Writes one assembly file per function or data range, the linker scripts, and the function list.

use crate::analyze::{Addresses, Evidence};
use crate::images68::Image68;
use crate::layout::{Corpus, IMAGES, Layout};
use crate::ppc::Flow;
use crate::rom::{RODATA_END, Rom, TEXT_END};
use std::collections::{BTreeMap, BTreeSet};
use std::fmt::Write;
use std::fs;
use std::path::Path;
use std::process::Command;

type Files = Vec<(u32, String)>;

/// Folders of the results: the assembly, the linker scripts and object files, and the function list.
pub struct Place {
    asm: String,
    work: String,
    pub list: String,
}

impl Place {
    pub fn new(asm: &str, work: &str, list: &str) -> Place {
        let [asm, work, list] = [asm, work, list].map(str::to_string);
        Place { asm, work, list }
    }
}

pub struct Ppc<'a> {
    pub rom: &'a Rom,
    pub layout: &'a Layout,
    pub corpus: &'a Corpus,
    pub addrs: &'a BTreeMap<u32, Addresses>,
}

impl Ppc<'_> {
    fn is_entry(&self, a: u32) -> bool {
        self.corpus.funcs.contains_key(&a) || self.corpus.alternates.contains_key(&a)
    }

    /// Symbol for an address used as a value.
    fn symbol(&self, a: u32) -> String {
        if self.is_entry(a) {
            return format!("fn_{a:08X}");
        }
        match self.corpus.owner(a) {
            Some(f) if f.tables.iter().any(|t| t.addr == a) => format!("jtbl_{a:08X}"),
            Some(_) => format!("0x{a:08X}"),
            None => format!("dat_{a:08X}"),
        }
    }

    fn function(&self, start: u32, externs: &mut BTreeSet<u32>) -> String {
        let f = &self.corpus.funcs[&start];
        let addrs = &self.addrs[&start];
        let local = |t: u32| t != start && (f.start..f.end).contains(&t) && !self.is_entry(t);
        let label = |t: u32| {
            if local(t) {
                format!(".L_{t:08X}")
            } else {
                format!("fn_{t:08X}")
            }
        };
        let mut labels: BTreeSet<u32> = f
            .insns
            .values()
            .filter_map(|i| i.target())
            .filter(|&t| local(t))
            .collect();
        labels.extend(f.tables.iter().flat_map(|t| t.targets.iter().copied()));

        let mut out = format!(".globl fn_{start:08X}\n.type fn_{start:08X}, @function\n");
        let mut a = start;
        while a < f.end {
            if self.is_entry(a) {
                if a != start {
                    let _ = writeln!(out, ".globl fn_{a:08X}");
                }
                let _ = writeln!(out, "fn_{a:08X}:");
            } else if labels.contains(&a) {
                let _ = writeln!(out, ".L_{a:08X}:");
            }
            if let Some(t) = f.tables.iter().find(|t| t.addr == a) {
                let _ = writeln!(out, "jtbl_{a:08X}:");
                for x in &t.targets {
                    let _ = writeln!(out, "    .4byte .L_{x:08X} - jtbl_{a:08X}");
                }
                a = t.end();
                continue;
            }
            let word = self.rom.word(a).unwrap();
            let text = match f.insns.get(&a) {
                None => format!(".4byte 0x{word:08X}"),
                Some(i) => {
                    let value = addrs
                        .low
                        .get(&a)
                        .map(|v| (*v, "l"))
                        .or_else(|| addrs.high.get(&a).map(|v| (*v, "ha")));
                    let low = value.and_then(|(v, part)| {
                        let own = IMAGES.iter().any(|(_, lo, hi)| {
                            (lo..hi).contains(&&start) && (lo..hi).contains(&&v)
                        });
                        let ram = start < crate::rom::TEXT_END && v >= crate::rom::TEXT_END;
                        if v < 0x100 || !(own || ram) {
                            return None;
                        }
                        let s = self.symbol(v);
                        if s.starts_with("0x") {
                            return None;
                        }
                        if s.starts_with("dat_") {
                            externs.insert(v);
                        }
                        Some(format!("{s}@{part}"))
                    });
                    i.text(&label, low.as_deref())
                }
            };
            let _ = writeln!(out, "/* {a:08X} {word:08X} */ {text}");
            a += 4;
        }
        let _ = writeln!(out, ".size fn_{start:08X}, . - fn_{start:08X}");
        out
    }

    fn data(&self, start: u32, end: u32, pointers: bool) -> String {
        let mut out = String::new();
        for a in (start..end).step_by(4) {
            let v = self.rom.word(a).unwrap();
            let _ = if pointers {
                writeln!(out, "/* {a:08X} */ .4byte {}", self.symbol(v))
            } else {
                writeln!(out, "/* {a:08X} */ .4byte 0x{v:08X}")
            };
        }
        out
    }

    pub fn write(&self, root: &Path, to: &Place) {
        for (name, lo, hi) in IMAGES {
            let mut externs = BTreeSet::new();
            let mut files: Files = Vec::new();
            for f in self.corpus.funcs.range(lo..hi).map(|(_, f)| f) {
                files.push((f.start, self.function(f.start, &mut externs)));
            }
            for r in self
                .layout
                .ranges
                .iter()
                .filter(|r| (lo..hi).contains(&r.start))
            {
                let text = if r.kind == "m68k" {
                    format!(".incbin \"{}/net.bin\"\n", to.work)
                } else {
                    self.data(r.start, r.end, r.kind == "pointers")
                };
                files.push((r.start, text));
            }
            let mut ld = String::new();
            for e in externs {
                let _ = writeln!(ld, "dat_{e:08X} = 0x{e:08X};");
            }
            emit(root, to, name, lo, files, &ld);
        }
    }

    /// Values of the constants that the instruction at `a` loads or points a load to.
    fn constants(&self, start: u32, a: u32) -> Vec<u32> {
        let f = &self.corpus.funcs[&start];
        let Some(&v) = self.addrs[&start].low.get(&a) else {
            return vec![];
        };
        let i = &f.insns[&a];
        let words = |v: u32, name: &str| -> Vec<u32> {
            let n = match name {
                "lfs" => 1,
                "lfd" => 2,
                _ => 0,
            };
            (0..n)
                .filter(|_| (TEXT_END..RODATA_END).contains(&v))
                .filter_map(|k| self.rom.word(v + 4 * k))
                .collect()
        };
        if i.name() != "addi" {
            return words(v, i.name());
        }
        let mut out = vec![];
        for n in f.insns.range(a + 4..).map(|x| x.1) {
            if n.ra() == i.rd() {
                out.extend(words(v.wrapping_add_signed(n.si()), n.name()));
            }
            if n.effect().1.gpr >> i.rd() & 1 != 0 {
                break;
            }
        }
        out
    }

    /// Code with addresses replaced by the order of their first use, to group identical functions.
    fn shape(&self, start: u32) -> Vec<u32> {
        let f = &self.corpus.funcs[&start];
        let addrs = &self.addrs[&start];
        let mut seen = vec![start];
        let mut order = |v: u32| {
            let n = seen.iter().position(|&x| x == v).unwrap_or(seen.len());
            if n == seen.len() {
                seen.push(v);
            }
            n as u32
        };
        let mut code = Vec::new();
        let mut rest = Vec::new();
        for a in (f.start..f.end).step_by(4) {
            let w = self.rom.word(a).unwrap();
            code.push(match f.insns.get(&a) {
                Some(i) if matches!(i.flow(), Flow::Call(_)) => {
                    rest.extend(i.target().map(&mut order));
                    w & 0xFC00_0003
                }
                Some(_) if addrs.low.contains_key(&a) || addrs.high.contains_key(&a) => {
                    rest.extend(addrs.low.get(&a).copied().map(&mut order));
                    rest.extend(self.constants(start, a));
                    w & 0xFFFF_0000
                }
                _ => w,
            });
        }
        code.push(code.len() as u32);
        code.extend(rest);
        code
    }

    pub fn rows(&self, refs: &BTreeMap<u32, Evidence>, hand: &dyn Fn(u32) -> bool) -> Vec<String> {
        let mut first: BTreeMap<(bool, Vec<u32>), u32> = BTreeMap::new();
        let none = Evidence::default();
        let mut out = Vec::new();
        for (image, lo, hi) in IMAGES {
            for (&s, f) in self.corpus.funcs.range(lo..hi) {
                let twin = *first.entry((hand(s), self.shape(s))).or_insert(s);
                let entries: Vec<u32> = std::iter::once(s)
                    .chain(
                        self.corpus
                            .alternates
                            .iter()
                            .filter(|(_, o)| **o == s)
                            .map(|(a, _)| *a),
                    )
                    .collect();
                let count = |pick: &dyn Fn(&Evidence) -> usize| {
                    entries
                        .iter()
                        .map(|e| pick(refs.get(e).unwrap_or(&none)))
                        .sum::<usize>()
                };
                let (calls, jumps) = (count(&|e| e.callers.len()), count(&|e| e.jumps.len()));
                let (data, code) = (count(&|e| e.data.len()), count(&|e| e.code.len()));
                let reverse = f.insns.values().any(|i| i.name().ends_with("brx"));
                let kind = match (hand(s), reverse) {
                    (true, _) => "asm",
                    (false, true) => "c+asm",
                    (false, false) => "c",
                };
                let vector = lo + 0x100 <= s && s < lo + 0x1500 && s & 0xFF == 0;
                let evidence = if calls > 0 {
                    "call"
                } else if data > 0 {
                    "pointer"
                } else if code > 0 {
                    "address"
                } else if jumps > 0 {
                    "jump"
                } else if vector || s == lo {
                    "vector"
                } else {
                    "none"
                };
                out.push(format!(
                    "{image}\t{s:08X}\t{:08X}\t{}\t{kind}\t{evidence}\t{calls}\t{data}\t{code}\t{}\t{}\t{}",
                    f.end,
                    f.end - s,
                    f.calls.len(),
                    f.tables.len(),
                    if twin == s { "-".into() } else { format!("{twin:08X}") },
                ));
            }
        }
        out
    }
}

pub const HEADER: &str = "# image\tstart\tend\tbytes\tkind\tevidence\tcallers\tdata_refs\tcode_refs\tcallees\ttables\tsame_as";

fn emit(root: &Path, to: &Place, name: &str, base: u32, mut files: Files, symbols: &str) {
    files.sort();
    let dir = root.join(&to.asm).join(name);
    fs::create_dir_all(&dir).unwrap();
    let keep: BTreeSet<String> = files.iter().map(|(a, _)| format!("{a:08X}.s")).collect();
    let mut ld = String::from(symbols);
    let _ = writeln!(ld, "SECTIONS {{\n.text 0x{base:08X} : SUBALIGN(2) {{");
    for (a, text) in &files {
        let path = dir.join(format!("{a:08X}.s"));
        let text = format!(".text\n{text}");
        if fs::read_to_string(&path).ok().as_deref() != Some(&text) {
            fs::write(&path, text).unwrap();
        }
        let _ = writeln!(ld, "{}/obj/{name}/{a:08X}.o(.text)", to.work);
    }
    let _ = writeln!(ld, "}}\n/DISCARD/ : {{ *(*) }}\n}}");
    let work = root.join(&to.work);
    fs::create_dir_all(&work).unwrap();
    fs::write(work.join(format!("{name}.ld")), ld).unwrap();
    for e in fs::read_dir(&dir).unwrap().flatten() {
        let n = e.file_name().into_string().unwrap();
        assert!(
            keep.contains(&n),
            "{}/{n} is not a part of the split, delete it",
            dir.display()
        );
    }
}

/// One line of GNU objdump output for the 68000.
pub struct Line68 {
    pub addr: u32,
    pub len: u32,
    pub text: String,
}

pub fn objdump68(root: &Path, i: &Image68, a: u32, b: u32) -> Vec<Line68> {
    let file = if i.name == "sound" {
        "rom/sound.bin"
    } else {
        "rom/net68k.bin"
    };
    let out = Command::new(root.join("build/toolchain/m68k-elf/bin/m68k-elf-objdump"))
        .args(["-D", "-z", "-b", "binary", "-m", "m68k:68000"])
        .args([
            format!("--adjust-vma={}", i.base),
            format!("--start-address={a}"),
            format!("--stop-address={b}"),
            file.into(),
        ])
        .output()
        .unwrap();
    let mut lines: Vec<Line68> = Vec::new();
    for l in String::from_utf8(out.stdout).unwrap().lines() {
        let mut p = l.splitn(3, '\t');
        let Some(addr) = p
            .next()
            .and_then(|x| u32::from_str_radix(x.trim().trim_end_matches(':'), 16).ok())
        else {
            continue;
        };
        let len = p
            .next()
            .unwrap_or("")
            .split_whitespace()
            .map(|h| h.len() as u32 / 2)
            .sum();
        match p.next() {
            Some(t) => lines.push(Line68 {
                addr,
                len,
                text: t.trim().to_string(),
            }),
            None => lines.last_mut().unwrap().len += len,
        }
    }
    lines
}

/// objdump prints the displacement of an indexed operand in hex without a prefix.
fn decimal_index(text: &str) -> String {
    let mut out = String::new();
    let mut rest = text;
    while let Some(p) = rest.find("@(") {
        let (head, tail) = rest.split_at(p + 2);
        out.push_str(head);
        rest = tail;
        if let Some(n) = tail
            .find(",%")
            .filter(|n| tail[..*n].chars().all(|c| c.is_ascii_hexdigit()) && *n > 0)
        {
            out.push_str(&(u64::from_str_radix(&tail[..n], 16).unwrap() as i8).to_string());
            rest = &tail[n..];
        }
    }
    out + rest
}

/// The assembler fills the unused half of a negative byte immediate, and the ROM has zero there.
fn byte_immediate(text: &str) -> String {
    let byte = text
        .split_whitespace()
        .next()
        .is_some_and(|m| m.ends_with('b'));
    let Some(p) = text.find("#-").filter(|_| byte) else {
        return text.into();
    };
    let tail = &text[p + 2..];
    let n = tail
        .find(|c: char| !c.is_ascii_digit())
        .unwrap_or(tail.len());
    format!(
        "{}#{}{}",
        &text[..p],
        256 - tail[..n].parse::<u32>().unwrap(),
        &tail[n..]
    )
}

/// Replaces addresses in objdump operands with labels and keeps the size of absolute operands.
fn relabel(
    i: &Image68,
    line: &Line68,
    name: &dyn Fn(u32) -> Option<String>,
    refs: &mut BTreeSet<u32>,
) -> String {
    let op = u16::from_be_bytes(i.slice(line.addr, line.addr + 2).try_into().unwrap());
    let mut fields = vec![op & 0x3F];
    if matches!(op >> 12, 1..=3) {
        fields.push((op >> 3 & 0x38) | (op >> 9 & 7));
    }
    let mut absolute = fields
        .into_iter()
        .filter(|f| matches!(f, 0x38 | 0x39))
        .map(|f| f == 0x39);
    let branch = line.text.starts_with('b') && op >> 12 == 6 || line.text.starts_with("db");
    // GNU as drops a zero displacement, so these keep their raw words.
    if line.text.contains("@(0)") {
        let words: Vec<String> = (0..line.len)
            .step_by(2)
            .map(|o| {
                u16::from_be_bytes(
                    i.slice(line.addr + o, line.addr + o + 2)
                        .try_into()
                        .unwrap(),
                )
            })
            .map(|w| format!("0x{w:04X}"))
            .collect();
        return format!(".short {} /* {} */", words.join(", "), line.text);
    }
    let source = byte_immediate(&decimal_index(&line.text));
    let mut out = String::new();
    let mut rest = source.as_str();
    while let Some(p) = rest.find("0x") {
        let (head, tail) = rest.split_at(p);
        out.push_str(head);
        let n = 2 + tail[2..]
            .find(|c: char| !c.is_ascii_hexdigit())
            .unwrap_or(tail.len() - 2);
        let v = u32::from_str_radix(&tail[2..n], 16).unwrap();
        let relative = head.ends_with("%pc@(") || branch;
        let long = !relative && absolute.next().unwrap();
        match name(v).filter(|_| relative || long) {
            Some(s) => {
                refs.insert(v);
                out.push_str(&s);
            }
            None => out.push_str(&tail[..n]),
        }
        if !relative {
            out.push_str(if long { ":l" } else { ":w" });
        }
        rest = &tail[n..];
        if branch
            && line.len == 2
            && i.owner(v).map(|f| f.start) != i.owner(line.addr).map(|f| f.start)
        {
            return format!(".short 0x{op:04X} /* {out} */");
        }
    }
    out + rest
}

pub fn write68(root: &Path, to: &Place, i: &Image68) {
    let name = |a: u32| -> Option<String> {
        if i.funcs.contains_key(&a) {
            Some(format!("fn_{a:08X}"))
        } else if i.program.insns.contains_key(&a) {
            Some(format!("loc_{a:08X}"))
        } else if (i.base.max(0x100)..i.end()).contains(&a)
            && i.ranges
                .iter()
                .any(|r| (r.start..r.end).contains(&a) && r.kind != "pad")
        {
            Some(format!("dat_{a:08X}"))
        } else {
            None
        }
    };
    let mut refs = BTreeSet::new();
    let mut text: BTreeMap<u32, String> = BTreeMap::new();
    let mut run: Option<(u32, u32)> = None;
    let mut runs = Vec::new();
    for x in i.program.insns.values() {
        match &mut run {
            Some(r) if r.1 == x.addr => r.1 += x.len,
            _ => runs.extend(run.replace((x.addr, x.addr + x.len))),
        }
    }
    runs.extend(run);
    for (a, b) in runs {
        for l in objdump68(root, i, a, b) {
            text.insert(l.addr, relabel(i, &l, &name, &mut refs));
        }
    }
    refs.extend(i.offsets.iter().map(|(a, _)| *a));
    let mut table_words: BTreeMap<u32, u32> = BTreeMap::new();
    for &(t, n) in &i.offsets {
        for k in 0..n {
            let v = t + u32::from(u16::from_be_bytes(
                i.slice(t + 2 * k, t + 2 * k + 2).try_into().unwrap(),
            ));
            refs.insert(v);
            table_words.insert(t + 2 * k, v);
        }
    }
    let body = |a: u32, b: u32| -> String {
        let mut out = String::new();
        let mut at = a;
        while at < b {
            if i.funcs.contains_key(&at) {
                let _ = writeln!(
                    out,
                    ".globl fn_{at:08X}\n.type fn_{at:08X}, @function\nfn_{at:08X}:"
                );
            } else if refs.contains(&at) {
                let n = name(at).unwrap();
                let _ = writeln!(out, ".globl {n}\n{n}:");
            }
            if let Some(x) = i.program.insns.get(&at) {
                let _ = writeln!(out, "/* {at:08X} */ {}", text[&at]);
                at += x.len;
            } else if let Some(v) = table_words.get(&at) {
                let base = i.offsets.iter().rev().find(|(t, _)| *t <= at).unwrap().0;
                let _ = writeln!(out, "    .short {} - dat_{base:08X}", name(*v).unwrap());
                at += 2;
            } else {
                let stop = refs.range(at + 1..).next().copied().unwrap_or(b).min(b);
                let stop = i
                    .program
                    .insns
                    .range(at..)
                    .next()
                    .map_or(stop, |(n, _)| stop.min(*n));
                let stop = table_words
                    .range(at..)
                    .next()
                    .map_or(stop, |(n, _)| stop.min(*n));
                for chunk in i.slice(at, stop).chunks(16) {
                    let bytes: Vec<String> = chunk.iter().map(|b| format!("0x{b:02X}")).collect();
                    let _ = writeln!(out, "    .byte {}", bytes.join(", "));
                }
                at = stop;
            }
        }
        out
    };
    let mut files: Files = Vec::new();
    let mut at = i.base;
    for f in i.funcs.values() {
        if at < f.start {
            files.push((at, body(at, f.start)));
        }
        files.push((
            f.start,
            body(f.start, f.end) + &format!(".size fn_{0:08X}, . - fn_{0:08X}\n", f.start),
        ));
        at = f.end;
    }
    if at < i.end() {
        files.push((at, body(at, i.end())));
    }
    emit(root, to, i.name, i.base, files, "");
}

pub fn rows68(i: &Image68) -> Vec<String> {
    let calls = |s: u32| {
        i.program.refs.get(&s).map_or(0, |r| {
            r.iter()
                .filter(|a| matches!(i.program.insns[a].flow, crate::m68k::Flow::Call(_)))
                .count()
        })
    };
    let mut first: BTreeMap<&[u8], u32> = BTreeMap::new();
    let mut out = Vec::new();
    for f in i.funcs.values() {
        let twin = *first.entry(i.slice(f.start, f.end)).or_insert(f.start);
        let callees: BTreeSet<u32> = i
            .program
            .insns
            .range(f.start..f.end)
            .filter_map(|(_, x)| {
                if let crate::m68k::Flow::Call(t) = x.flow {
                    Some(t)
                } else {
                    None
                }
            })
            .collect();
        let evidence = if calls(f.start) > 0 {
            "call"
        } else if i.vectors.contains(&f.start) {
            "vector"
        } else {
            "none"
        };
        let tables = i
            .offsets
            .iter()
            .filter(|(t, _)| (f.start..f.end).contains(t))
            .count();
        out.push(format!(
            "{}\t{:08X}\t{:08X}\t{}\tm68k\t{evidence}\t{}\t{}\t0\t{}\t{tables}\t{}",
            i.name,
            f.start,
            f.end,
            f.end - f.start,
            calls(f.start),
            u32::from(i.vectors.contains(&f.start)),
            callees.len(),
            if twin == f.start {
                "-".into()
            } else {
                format!("{twin:08X}")
            },
        ));
    }
    out
}
