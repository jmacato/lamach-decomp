mod analyze;
mod assets;
mod banks;
mod compile;
mod copies;
mod data;
mod images68;
mod layout;
mod link;
mod link68;
mod m68k;
mod matching;
mod names;
mod ppc;
mod rename;
mod rom;
mod split;
mod style68;
mod verify;
mod walk;

use analyze::{Addresses, addresses, references};
use images68::Image68;
use layout::{Corpus, Files, Layout, hex, tile, tsv};
use rom::Rom;
use std::collections::BTreeMap;
use std::path::Path;

struct World {
    rom: Rom,
    layout: Layout,
    corpus: Corpus,
    addrs: BTreeMap<u32, Addresses>,
    m68k: Vec<Image68>,
    handwritten: Vec<(u32, u32)>,
    files: Files,
}

impl World {
    fn load(root: &Path) -> World {
        let rom = Rom::load(root);
        let layout = Layout::load(root);
        let corpus = tile(&rom, &layout);
        let addrs = corpus
            .funcs
            .values()
            .map(|f| (f.start, addresses(f)))
            .collect();
        let m68k = ["sound", "net"].map(|n| images68::load(root, n)).into();
        let handwritten = tsv(&root.join("config/ppc-handwritten.tsv"))
            .iter()
            .map(|r| (hex(&r[0]), hex(&r[1])))
            .collect();
        World {
            files: layout::files(root),
            rom,
            layout,
            corpus,
            addrs,
            m68k,
            handwritten,
        }
    }

    /// End of the source at `start`, which can hold several functions.
    fn source_end(&self, start: u32) -> u32 {
        let file = self.files.get(&start).copied();
        file.unwrap_or_else(|| self.corpus.funcs[&start].end)
    }

    fn is_handwritten(&self, a: u32) -> bool {
        self.handwritten.iter().any(|&(s, e)| (s..e).contains(&a))
    }
}

/// Prints the problems and the verdict. The process fails when there is a problem.
fn verdict(name: &str, problems: &[String]) {
    problems.iter().for_each(|p| println!("{p}"));
    println!(
        "{name}: {}",
        if problems.is_empty() { "PASS" } else { "FAIL" }
    );
    if !problems.is_empty() {
        std::process::exit(1);
    }
}

fn tile_command(w: &World) {
    let mut problems = w.corpus.problems.clone();
    problems.extend(layout::file_problems(&w.corpus, &w.files));
    for (name, lo, hi) in layout::IMAGES {
        let f = w.corpus.funcs.range(lo..hi);
        let bytes: u32 = f.clone().map(|(_, f)| f.end - f.start).sum();
        println!(
            "{name}: {} functions, {bytes} bytes of code, {} bytes of image",
            f.count(),
            hi - lo
        );
    }
    for i in &w.m68k {
        let bytes: u32 = i.funcs.values().map(|f| f.end - f.start).sum();
        println!(
            "{}: {} functions, {bytes} bytes of code, {} bytes of image",
            i.name,
            i.funcs.len(),
            i.bytes.len()
        );
        problems.extend(i.problems.iter().map(|p| format!("{}: {p}", i.name)));
    }
    verdict("tile", &problems);
}

fn refs_command(w: &World, root: &Path) {
    let refs = references(&w.rom, &w.layout, &w.corpus, &w.addrs, &|a| {
        !w.is_handwritten(a)
    });
    let listed: BTreeMap<u32, u32> = tsv(&root.join("config/ppc-entries.tsv"))
        .iter()
        .map(|r| (hex(&r[0]), hex(&r[1])))
        .collect();
    let mut problems = Vec::new();
    if listed != w.corpus.alternates {
        problems.push(format!(
            "config/ppc-entries.tsv does not match {:08X?}",
            w.corpus.alternates
        ));
    }
    let known = |a: u32| w.corpus.funcs.contains_key(&a) || listed.contains_key(&a);
    let mut total = [0usize; 4];
    for (t, e) in &refs {
        for (n, s) in [&e.callers, &e.jumps, &e.data, &e.code]
            .into_iter()
            .enumerate()
        {
            total[n] += s.len();
        }
        if !known(*t) {
            problems.push(format!(
                "{t:08X} is not an entry: {:08X?} {:08X?} {:08X?}",
                e.callers, e.jumps, e.code
            ));
        }
    }
    problems.extend(analyze::missed_pointers(&w.rom, &w.corpus, &listed));
    println!(
        "calls {} jumps {} data pointers {} address constants {}",
        total[0], total[1], total[2], total[3]
    );
    verdict("refs", &problems);
}

/// `where <address>...`: prints the source of the function that holds each address.
fn where_command(w: &World, root: &Path, args: &[String]) -> Result<(), String> {
    let origins = copies::origins(&w.files, root);
    for a in args {
        let a = address(a)?;
        let Some(f) = w.corpus.funcs.range(..=a).next_back().map(|f| f.1) else {
            continue;
        };
        let file = w.files.range(..=f.start).next_back();
        let source = file.filter(|r| f.start < *r.1).map(|r| *r.0);
        let source = source.or_else(|| origins.get(&f.start).copied().flatten());
        match source {
            _ if a >= f.end => println!("{a:08X}: not in a function"),
            Some(s) => {
                let path = names::source(root, "main", s);
                println!("{a:08X}: {}", path.strip_prefix(root).unwrap().display());
            }
            None => println!("{a:08X}: handwritten, no C source"),
        }
    }
    Ok(())
}

fn livein_command(w: &World, root: &Path) {
    let excused: BTreeMap<u32, String> = tsv(&root.join("config/ppc-exceptions.tsv"))
        .into_iter()
        .map(|r| (hex(&r[0]), r[1].clone()))
        .collect();
    let mut problems = Vec::new();
    let mut checked = 0;
    for f in w
        .corpus
        .funcs
        .values()
        .filter(|f| !w.is_handwritten(f.start))
    {
        checked += 1;
        let why = analyze::handwritten(f);
        if why.is_empty() == excused.contains_key(&f.start) {
            let regs = analyze::describe(analyze::abi_violation(f));
            problems.push(format!("{:08X} [{regs}] {}", f.start, why.join(", ")));
        }
        problems.extend(analyze::stack_problems(f));
    }
    println!(
        "{checked} compiled functions checked, {} listed exceptions",
        excused.len()
    );
    verdict("livein", &problems);
}

/// `split [<folder>]`: writes the assembly to `asm`, the linker scripts and `functions.tsv` to `build`. With a
/// folder, it writes all of them there.
fn split_command(w: &World, root: &Path, folder: Option<&String>) {
    let to = match folder {
        Some(folder) => split::Place::new(&format!("{folder}/asm"), folder, folder),
        None => split::Place::new("asm", "build", "build"),
    };
    let p = split::Ppc {
        rom: &w.rom,
        layout: &w.layout,
        corpus: &w.corpus,
        addrs: &w.addrs,
    };
    p.write(root, &to);
    let refs = references(&w.rom, &w.layout, &w.corpus, &w.addrs, &|a| {
        !w.is_handwritten(a)
    });
    let mut rows = p.rows(&refs, &|a| w.is_handwritten(a));
    for i in &w.m68k {
        split::write68(root, &to, i);
        rows.extend(split::rows68(i));
    }
    let text = format!("{}\n{}\n", split::HEADER, rows.join("\n"));
    std::fs::write(root.join(&to.list).join("functions.tsv"), text).unwrap();
    println!("{} functions", rows.len());
}

const USAGE: [(&str, &str); 13] = [
    ("match", "[-a] [<source>...]"),
    ("where", "<address>..."),
    ("peek", "<address> [<words>]"),
    ("rename", "[sound|net] <old> <new>"),
    ("link", ""),
    ("link68", "[sound|net]"),
    ("copies", ""),
    ("split", "[<folder>]"),
    ("tile", ""),
    ("refs", ""),
    ("livein", ""),
    ("decode", ""),
    ("census", ""),
];

/// Prints how to use one command, or all of them, and stops.
fn usage(command: &str) -> ! {
    let known = USAGE.iter().any(|u| u.0 == command);
    for (name, args) in USAGE.iter().filter(|u| !known || u.0 == command) {
        eprintln!("{}", format!("usage: ./lamach {name} {args}").trim_end());
    }
    std::process::exit(2);
}

/// The address in an argument.
fn address(word: &str) -> Result<u32, String> {
    u32::from_str_radix(word, 16).map_err(|_| format!("{word} is not an address"))
}

fn main() {
    let args: Vec<String> = std::env::args().skip(1).collect();
    let root = Path::new(".");
    let command = args.first().map_or("", String::as_str);
    let needed = match command {
        "where" | "peek" => 1,
        "rename" => 2,
        _ => 0,
    };
    if !USAGE.iter().any(|u| u.0 == command) || args.len() <= needed {
        usage(command);
    }
    if command == "peek" {
        return finish(peek_command(root, &args[1..]));
    }
    if command == "rename" {
        return finish(rename::command(root, &args[1..]));
    }
    let w = World::load(root);
    if let Err(e) = assets::write(&w.rom, root)
        .and_then(|()| names::write(root))
        .and_then(|()| banks::write(root))
    {
        return finish(Err(e));
    }
    match command {
        "where" => finish(where_command(&w, root, &args[1..])),
        "match" => match match_command(&w, root, &args[1..]) {
            Ok(true) => {}
            Ok(false) => std::process::exit(1),
            Err(e) => finish(Err(e)),
        },
        "copies" => {
            if !copies::copies(&w, root) {
                std::process::exit(1);
            }
        }
        "link" => {
            if !link::link(&w, root) {
                std::process::exit(1);
            }
        }
        "link68" => {
            if !link68::link68(&w, root, &args[1..]) {
                std::process::exit(1);
            }
        }
        "tile" => tile_command(&w),
        "refs" => refs_command(&w, root),
        "livein" => livein_command(&w, root),
        "split" => split_command(&w, root, args.get(1)),
        "decode" => verdict("decode", &verify::decode(&w, root)),
        "census" => verdict("census", &verify::census(&w, root)),
        _ => usage(command),
    }
}

/// Prints the error, and gives the process the exit status 1.
fn finish(result: Result<(), String>) {
    if let Err(e) = result {
        println!("{e}");
        std::process::exit(1);
    }
}

/// `match [-a] [<source>...]`: compiles sources of `src/main` and compares them with the ROM. True when all are equal.
/// Without a source, it takes all sources. `-a` prints also the equal instructions.
fn match_command(w: &World, root: &Path, args: &[String]) -> Result<bool, String> {
    let all = args.first().is_some_and(|a| a == "-a");
    let words = &args[usize::from(all)..];
    if words.is_empty() {
        return Ok(compile::verify(w, root));
    }
    let tools = compile::Tools::load(root);
    let mut good = true;
    for word in words {
        let start = names::address(root, word)?;
        let label = names::label(root, start);
        let text = std::fs::read_to_string(names::source(root, "main", start))
            .map_err(|_| format!("{label} has no source in src/main"))?;
        let stem = root.join(format!("build/match/{start:08X}"));
        let end = w.source_end(start);
        let result = tools
            .compile(start, &text, &stem)
            .and_then(|o| tools.compare(w, start, end, o));
        match result {
            Ok(r) if r.is_match() => println!("{label}: match, {} bytes", end - start),
            Ok(r) => {
                let (bad, text) = matching::show(start, &r, all);
                let (n, m) = (r.theirs.len(), r.ours.len());
                println!("{label}: differs, {bad} of {n} lines, the source has {m}");
                r.notes.iter().for_each(|n| println!("  {n}"));
                print!("{text}");
                good = false;
            }
            Err(e) => {
                println!("{label}: {e}");
                good = false;
            }
        }
    }
    Ok(good)
}

/// `peek <address> <words>`: ROM words as hexadecimal, float and text.
fn peek_command(root: &Path, args: &[String]) -> Result<(), String> {
    let rom = Rom::load(root);
    let start = address(&args[0])?;
    if rom.word(start).is_none() {
        return Err(format!("{start:08X} is not in the program ROM"));
    }
    let words = args.get(1).map_or(Ok(4), |n| n.parse());
    for k in 0..words.map_err(|_| format!("{} is not a number", args[1]))? {
        let a = start + 4 * k;
        let Some(w) = rom.word(a) else { break };
        let text: String = w
            .to_be_bytes()
            .iter()
            .map(|&b| {
                if b.is_ascii_graphic() || b == b' ' {
                    b as char
                } else {
                    '.'
                }
            })
            .collect();
        println!("{a:08X} {w:08X} {:<14e} {text}", f32::from_bits(w));
    }
    Ok(())
}
