//! Compiles the C of the two 68000 programs, links it with their data, and compares the images with the ROM.

use crate::World;
use crate::compile::parallel;
use crate::images68::Image68;
use crate::layout::{hex, tsv};
use crate::style68::style;
use std::collections::{BTreeMap, BTreeSet};
use std::fmt::Write;
use std::fs;
use std::path::{Path, PathBuf};
use std::process::Command;

const TOOLS: &str = "build/toolchain/m68k-elf/bin/m68k-elf";
const FLAGS: [&str; 6] = [
    "-quiet",
    "-w",
    "-fomit-frame-pointer",
    "-O1",
    "-fno-function-cse",
    "-mfield-offset",
];
/// GCC writes a `nop` after the last `rts` of a function, which the ROM does not have.
const NO_NOP: &str = ".macro nop\n.endm\n";

fn call(root: &Path, tool: &str, args: &[String]) -> Result<String, String> {
    let out = Command::new(root.join(tool))
        .args(args)
        .current_dir(root)
        .output()
        .map_err(|e| format!("{tool}: {e}"))?;
    let error = String::from_utf8_lossy(&out.stderr);
    if out.status.success() && error.is_empty() {
        Ok(String::from_utf8_lossy(&out.stdout).into_owned())
    } else {
        let lines: Vec<&str> = error.lines().take(12).collect();
        Err(format!("{tool}: {}", lines.join("\n")))
    }
}

/// The assembler of the network program had one pass, so a branch to a later label is long.
fn one_pass_branches() -> String {
    let conditions = [
        "ra", "bsr", "hi", "ls", "cc", "cs", "ne", "eq", "pl", "mi", "ge", "lt", "gt", "le",
    ];
    let mut out = String::new();
    for c in conditions {
        let long = if c == "bsr" { "" } else { "b" };
        let _ = write!(
            out,
            ".macro mk_j{c}\n.macro j{c} l\n.ifdef \\l\n.purgem j{c}\nj{c} \\l\nmk_j{c}\n.else\n{long}{c}w \\l\n.endif\n.endm\n.endm\nmk_j{c}\n"
        );
    }
    out
}

/// Gives the numbered labels of one source names of their own.
fn own_labels(line: &str, source: &str) -> String {
    let word = |b: u8| b.is_ascii_alphanumeric() || b == b'_';
    let bytes = line.as_bytes();
    let mut out = String::new();
    for (i, c) in line.char_indices() {
        out.push(c);
        let first = i == 0 || !word(bytes[i - 1]);
        if c == 'L' && first && bytes.get(i + 1).is_some_and(u8::is_ascii_digit) {
            let _ = write!(out, "{source}_");
        }
    }
    out
}

/// Labels at the end of a text. They belong to the function that follows.
fn trailing_labels(text: &str) -> usize {
    let mut at = text.len();
    for line in text.lines().rev() {
        let label = line.starts_with('L') && line.ends_with(':');
        if !label && !line.starts_with('#') && !line.trim().starts_with(".globl") {
            break;
        }
        at -= line.len() + 1;
    }
    at
}

/// Address in a symbol: `_fn_006006E2`, `_loc_0060070E`, or `dat_00603B22` of a data file.
fn address(symbol: &str) -> Option<u32> {
    let symbol = symbol.trim_start_matches('_');
    let kinds = ["fn_", "loc_", "dat_"];
    let digits = kinds.iter().find_map(|k| symbol.strip_prefix(k))?;
    (digits.len() == 8).then(|| u32::from_str_radix(digits, 16).ok())?
}

/// Adds the output of the compiler to `parts`, which holds the text of each symbol with an address.
fn add(parts: &mut BTreeMap<u32, String>, source: &str, text: &str) -> Result<(), String> {
    let mut at = None;
    let mut head = String::new();
    let mut data = false;
    for line in text.lines() {
        let l = line.trim();
        if l == ".data" || l == ".text" {
            data = l == ".data";
            continue;
        }
        let drop = [".even", ".stab", "gcc2_compiled", "___gnu_compiled"];
        if data || drop.iter().any(|d| l.starts_with(d)) {
            continue;
        }
        let label = l.strip_suffix(':').filter(|l| l.starts_with('_'));
        if let Some(next) = label.and_then(address) {
            let old = at.map_or(&mut head, |a| parts.get_mut(&a).unwrap());
            let labels = old.split_off(trailing_labels(old));
            if parts.insert(next, labels).is_some() {
                return Err(format!("{next:08X} has two sources"));
            }
            at = Some(next);
        }
        let part = at.map_or(&mut head, |a| parts.get_mut(&a).unwrap());
        *part += &own_labels(line, source);
        part.push('\n');
    }
    Ok(())
}

/// Symbols that start with a word and hold a value: `_dat_00008000`, or `_K0x0000040B` for a constant.
fn values(text: &str, start: &str) -> BTreeSet<(String, u32)> {
    let mut out = BTreeSet::new();
    for (i, _) in text.match_indices(start) {
        let word = |c: &char| c.is_ascii_alphanumeric() || *c == '_';
        let name: String = text[i..].chars().take_while(word).collect();
        let digits = name[start.len()..].trim_start_matches("0x");
        if let Some(Ok(v)) = digits.get(..8).map(|h| u32::from_str_radix(h, 16)) {
            out.insert((name, v));
        }
    }
    out
}

/// Rows `<symbol> <name>` of one program.
type Names = Vec<(String, String)>;
/// Symbols with their values.
type Names68 = Vec<(String, u32)>;

struct Program<'a> {
    root: &'a Path,
    image: &'a Image68,
    /// Work files.
    dir: String,
    names: Names,
}

impl Program<'_> {
    fn sources(&self) -> Result<Vec<(String, PathBuf)>, String> {
        let dir = self.root.join("src").join(self.image.name);
        let list = fs::read_dir(&dir).map_err(|e| format!("{}: {e}", dir.display()))?;
        let list = list.flatten().map(|e| e.path());
        let list = list.filter(|p| p.extension().is_some_and(|e| e == "c"));
        let stem = |p: PathBuf| (p.file_stem().unwrap().to_string_lossy().into_owned(), p);
        let mut out: Vec<(String, PathBuf)> = list.map(stem).collect();
        out.sort();
        Ok(out)
    }

    /// Writes the header that gives each readable name its symbol.
    fn write_names(&self, sources: &[(String, PathBuf)]) -> Result<(), String> {
        let mut used = BTreeSet::new();
        let include = fs::read_dir(self.root.join("include")).map_err(|e| e.to_string())?;
        let headers = include.flatten().map(|e| e.path());
        let headers = headers.filter(|p| p.extension().is_some_and(|e| e == "h"));
        for path in headers.chain(sources.iter().map(|s| s.1.clone())) {
            let text = fs::read_to_string(&path).map_err(|e| format!("{}: {e}", path.display()))?;
            let word = |c: char| c.is_ascii_alphanumeric() || c == '_';
            used.extend(text.split(|c| !word(c)).map(String::from));
        }
        let mut text = String::new();
        let mut seen = BTreeSet::new();
        for (symbol, name) in &self.names {
            let table = format!("config/symbols68/{}.tsv", self.image.name);
            if address(symbol).is_none() {
                return Err(format!("{table}: {symbol} is not a symbol"));
            }
            if !seen.insert(symbol) || !seen.insert(name) {
                return Err(format!("{table}: {symbol} {name} is there two times"));
            }
            if !used.contains(name) {
                return Err(format!("{table}: no source uses {name}"));
            }
            let _ = writeln!(text, "#define {name} {symbol}");
        }
        let path = self.root.join(format!("{}/names.h", self.dir));
        fs::write(path, text).map_err(|e| e.to_string())
    }

    /// The readable name of an address, for a message.
    fn name(&self, a: u32) -> String {
        let row = self.names.iter().find(|r| address(&r.0) == Some(a));
        row.map_or(format!("{a:08X}"), |r| r.1.clone())
    }

    /// Compiles one source and returns the assembly.
    fn compile(&self, source: &str, path: &Path) -> Result<String, String> {
        let stem = format!("{}/{source}", self.dir);
        let error = |e: String| format!("{}: {e}", path.display());
        let mut args: Vec<String> = ["-E", "-P", "-undef", "-nostdinc", "-Iinclude", "-include"]
            .map(String::from)
            .into();
        args.push(format!("{}/names.h", self.dir));
        args.extend([path.display().to_string(), "-o".into(), format!("{stem}.i")]);
        call(self.root, "/usr/bin/cc", &args).map_err(error)?;
        let mut args: Vec<String> = FLAGS.map(String::from).into();
        let sound = self.image.name == "sound";
        args.push(if sound { "-m68030" } else { "-m68000" }.into());
        args.extend([format!("{stem}.i"), "-o".into(), format!("{stem}.s")]);
        fs::write(self.root.join(format!("{stem}.s")), "").map_err(|e| error(e.to_string()))?;
        call(self.root, "build/gcc-m68k/cc1", &args).map_err(error)?;
        let text = fs::read_to_string(self.root.join(format!("{stem}.s")));
        Ok(style(&text.map_err(|e| error(e.to_string()))?))
    }

    /// The data ranges between the functions, from `asm`.
    fn data(&self) -> Result<BTreeMap<u32, String>, String> {
        let dir = self.root.join("asm").join(self.image.name);
        let list = fs::read_dir(&dir).map_err(|e| format!("{}: {e}", dir.display()))?;
        let mut out = BTreeMap::new();
        let list = list.flatten().map(|e| e.path());
        for path in list.filter(|p| p.extension().is_some_and(|e| e == "s")) {
            let start = hex(&path.file_stem().unwrap().to_string_lossy());
            if !self.image.funcs.contains_key(&start) {
                let text = fs::read_to_string(&path).map_err(|e| e.to_string())?;
                out.insert(start, text.replace(".text", ""));
            }
        }
        Ok(out)
    }

    /// Gives each function without a source its bytes from the ROM, so the tool can compare the other functions.
    fn fill(&self, parts: &mut BTreeMap<u32, String>) -> Vec<String> {
        let mut known: BTreeMap<u32, String> = BTreeMap::new();
        for a in self.image.funcs.keys() {
            known.insert(*a, format!("fn_{a:08X}"));
        }
        for (symbol, _) in &self.names {
            let a = address(symbol).filter(|a| self.image.owner(*a).is_some());
            known.extend(a.map(|a| (a, symbol.clone())));
        }
        known.retain(|a, _| !parts.contains_key(a));
        let mut starts: BTreeSet<u32> = parts.keys().chain(known.keys()).copied().collect();
        starts.insert(self.image.end());
        for (a, symbol) in &known {
            let next = starts.range(a + 1..).next().unwrap_or(a);
            let mut text = format!(".globl _{symbol}\n_{symbol}:\n");
            for pair in self.image.slice(*a, *next).chunks(2) {
                let _ = writeln!(text, "\t.short 0x{:02x}{:02x}", pair[0], pair[1]);
            }
            parts.insert(*a, text);
        }
        let name = |a: &u32| format!("{} has no source", self.name(*a));
        known.keys().map(name).collect()
    }

    /// Links all parts in the order of their addresses, and returns the image and its labels.
    fn link(&self, parts: BTreeMap<u32, String>) -> Result<(Vec<u8>, String), String> {
        let body: String = parts.into_values().collect::<Vec<_>>().join("\n");
        let mut head = NO_NOP.to_string();
        if self.image.name == "net" {
            head += &one_pass_branches();
        }
        // The assembler gives an address 16 bits if it knows that the value fits. The network program uses short addresses
        // only for its settings.
        let own: BTreeSet<&str> = body
            .lines()
            .filter_map(|l| l.trim().strip_suffix(':'))
            .collect();
        let data = values(&body, "_dat_")
            .into_iter()
            .filter(|d| !own.contains(d.0.as_str()));
        let short = |d: &(String, u32)| self.image.name == "sound" || d.1 < 0x400;
        let (known, long): (Names68, Names68) = data.partition(short);
        for (name, v) in known.into_iter().chain(values(&body, "_K")) {
            let _ = writeln!(head, ".set {name}, 0x{v:X}");
        }
        let stem = format!("{}/program", self.dir);
        let write = |ext: &str, text: String| {
            fs::write(self.root.join(format!("{stem}.{ext}")), text).map_err(|e| e.to_string())
        };
        write("s", format!("{head}.text\n{body}"))?;
        write(
            "ld",
            format!(
                "SECTIONS {{ . = 0x{:X}; .text : SUBALIGN(2) {{ *(.text) }} }}\n",
                self.image.base
            ),
        )?;
        let file = |ext: &str| format!("{stem}.{ext}");
        let run =
            |tool: &str, args: Vec<String>| call(self.root, &format!("{TOOLS}-{tool}"), &args);
        let text = |list: &[&str]| -> Vec<String> { list.iter().map(|s| s.to_string()).collect() };
        run(
            "as",
            text(&[
                "-m68000",
                "--register-prefix-optional",
                &file("s"),
                "-o",
                &file("o"),
            ]),
        )?;
        let mut args = text(&["-T", &file("ld"), &file("o"), "-o", &file("elf")]);
        args.extend(
            long.into_iter()
                .map(|(n, v)| format!("--defsym={n}=0x{v:X}")),
        );
        run("ld", args)?;
        run(
            "objcopy",
            text(&["-O", "binary", "-j", ".text", &file("elf"), &file("bin")]),
        )?;
        let labels = run("nm", text(&["-n", &file("elf")]))?;
        let made = fs::read(self.root.join(file("bin"))).map_err(|e| e.to_string())?;
        Ok((made, labels))
    }

    /// Prints the result, and returns the problems.
    fn check(&self) -> Result<Vec<String>, String> {
        let i = self.image;
        fs::create_dir_all(self.root.join(&self.dir)).map_err(|e| e.to_string())?;
        let old = format!("{}/program.bin", self.dir);
        fs::write(self.root.join(old), "").map_err(|e| e.to_string())?;
        let sources = self.sources()?;
        self.write_names(&sources)?;
        let texts = parallel(sources.clone(), &|(s, path)| self.compile(&s, &path));
        let mut parts = self.data()?;
        for ((s, _), text) in sources.iter().zip(texts) {
            add(&mut parts, s, &text?)?;
        }
        let mut problems = self.fill(&mut parts);
        let (made, labels) = self.link(parts)?;
        let mut last = (String::new(), 0);
        for l in labels.lines() {
            let f: Vec<&str> = l.split_whitespace().collect();
            let [at, _, name] = f[..] else { continue };
            let Some(place) = address(name) else {
                continue;
            };
            let name = self.name(place);
            let shift = i64::from(hex(at)) - i64::from(place);
            if shift != last.1 {
                let (place, bytes) = (&last.0, shift - last.1);
                problems.push(format!(
                    "the code from {place} to {name} has {bytes:+} bytes"
                ));
            }
            last = (name, shift);
        }
        let differ: Vec<u32> = made
            .iter()
            .zip(&i.bytes)
            .zip(i.base..)
            .filter(|((a, b), _)| a != b)
            .map(|(_, a)| a)
            .collect();
        if let Some(first) = differ.first().filter(|_| last.1 == 0) {
            let mut places = BTreeSet::new();
            for a in &differ {
                places.insert(i.owner(*a).map(|f| f.start));
            }
            problems.push(format!(
                "{} bytes differ, first at {first:08X}",
                differ.len()
            ));
            problems.extend(
                places
                    .into_iter()
                    .flatten()
                    .map(|f| format!("{} differs", self.name(f))),
            );
        }
        if made.len() != i.bytes.len() {
            problems.push(format!(
                "the image has {} bytes, the ROM {}",
                made.len(),
                i.bytes.len()
            ));
        }
        let code: u32 = i.funcs.values().map(|f| f.end - f.start).sum();
        println!(
            "{}: {} sources, {} functions, {code} bytes of code, image of {} bytes, {} bytes differ",
            i.name,
            sources.len(),
            i.funcs.len(),
            made.len(),
            differ.len()
        );
        Ok(problems)
    }
}

/// `link68 [<image>...]`: true when the images are equal to the ROM.
pub fn link68(w: &World, root: &Path, only: &[String]) -> bool {
    let mut good = true;
    for word in only.iter().filter(|o| w.m68k.iter().all(|i| i.name != **o)) {
        println!("{word} is not a 68000 program. Use sound or net.");
        good = false;
    }
    for image in &w.m68k {
        if !only.is_empty() && !only.iter().any(|n| n == image.name) {
            continue;
        }
        let dir = format!("build/m68k/{}", image.name);
        let table = root.join(format!("config/symbols68/{}.tsv", image.name));
        let names = tsv(&table)
            .into_iter()
            .map(|r| (r[0].clone(), r[1].clone()));
        let names = names.collect();
        let program = Program {
            root,
            image,
            dir,
            names,
        };
        let problems = program.check().unwrap_or_else(|e| vec![e]);
        for p in problems.iter().take(20) {
            println!("{}: {p}", image.name);
        }
        good &= problems.is_empty();
    }
    good
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn labels_get_the_name_of_their_source() {
        assert_eq!(own_labels("\tjeq L12", "note"), "\tjeq Lnote_12");
        assert_eq!(own_labels("_KL2 L x", "note"), "_KL2 L x");
    }

    #[test]
    fn a_function_takes_the_labels_in_front_of_it() {
        let text = "\t.text\n_fn_00000010:\n\trts\n\t.data\n\t.long 1\n\t.text\nL2:\n#APP\n.globl _fn_00000030\n_fn_00000030:\n\trts\n";
        let mut parts = BTreeMap::new();
        add(&mut parts, "note", text).unwrap();
        assert_eq!(parts[&0x10], "_fn_00000010:\n\trts\n");
        assert_eq!(
            parts[&0x30],
            "Lnote_2:\n#APP\n.globl _fn_00000030\n_fn_00000030:\n\trts\n"
        );
        assert!(add(&mut parts, "voice", "_loc_00000030:\n").is_err());
    }

    #[test]
    fn names_hold_values() {
        let found = values("move.l #_K0x00FFFFFF,_dat_00000C10", "_K");
        assert_eq!(found, BTreeSet::from([("_K0x00FFFFFF".into(), 0xFF_FFFF)]));
    }
}
