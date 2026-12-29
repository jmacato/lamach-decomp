//! Compiles the sources and compares them with the ROM.

use crate::World;
use crate::layout::{hex, tsv};
use crate::matching::{self, Outcome};
use crate::names::{self, Names};
use std::collections::BTreeMap;
use std::collections::hash_map::DefaultHasher;
use std::fs;
use std::hash::{Hash, Hasher};
use std::path::{Path, PathBuf};
use std::process::{Command, Stdio};
use std::sync::Mutex;
use std::sync::atomic::{AtomicUsize, Ordering};
use std::time::{Duration, Instant};

#[derive(Clone, Debug)]
pub struct Row {
    pub start: u32,
    pub status: String,
    pub bad: usize,
    pub lines: usize,
    pub cause: String,
}

pub struct Tools {
    root: PathBuf,
    flags: Vec<(u32, u32, String)>,
    pub names: BTreeMap<String, u32>,
    pub symbols: Names,
    /// Hash of everything besides the source text that decides a comparison.
    base: u64,
    fresh: bool,
}

fn base(root: &Path) -> u64 {
    let mut h = DefaultHasher::new();
    let read = |p: PathBuf| fs::read(p).unwrap_or_default();
    for p in [
        "build/gcc-powerpc/cc1",
        "build/toolchain/powerpc-eabi/bin/powerpc-eabi-as",
        "config/names.tsv",
        "config/assets.tsv",
    ] {
        read(root.join(p)).hash(&mut h);
    }
    names::rows(root).hash(&mut h);
    let folders = ["include", "build/rom"].map(|d| fs::read_dir(root.join(d)));
    let headers = folders.into_iter().flatten().flatten().flatten();
    let mut headers: Vec<PathBuf> = headers.map(|e| e.path()).collect();
    headers.sort();
    for p in headers {
        (p.file_name(), read(p.clone())).hash(&mut h);
    }
    for code in [
        include_str!("compile.rs"),
        include_str!("matching.rs"),
        include_str!("copies.rs"),
        include_str!("ppc.rs"),
    ] {
        code.hash(&mut h);
    }
    h.finish()
}

/// The first message of a tool: the text after `mark` in its output.
fn message(log: &Path, mark: &str, other: String) -> String {
    let log = fs::read_to_string(log).unwrap_or_default();
    let line = log.lines().find_map(|l| l.split_once(mark));
    line.map_or(other, |l| l.1.to_string())
}

impl Tools {
    /// File that exists when this source gave the ROM bytes of the function before, with the same tools.
    /// The environment variable `FRESH` turns this off.
    pub fn proof(&self, w: &World, start: u32, first: u32, text: &str) -> PathBuf {
        let key = |seed: u32| {
            let mut h = DefaultHasher::new();
            (seed, self.base, start, first, text, self.flags(start)).hash(&mut h);
            for a in (start..w.source_end(start)).step_by(4) {
                w.rom.word(a).hash(&mut h);
            }
            h.finish()
        };
        let dir = self.root.join("build/proofs");
        dir.join(format!("{start:08X}.{:016x}{:016x}", key(1), key(2)))
    }

    pub fn is_proven(&self, proof: &Path) -> bool {
        !self.fresh && proof.exists()
    }

    pub fn load(root: &Path) -> Tools {
        fs::create_dir_all(root.join("build/proofs")).unwrap();
        Tools {
            symbols: Names::load(root),
            base: base(root),
            fresh: std::env::var_os("FRESH").is_some(),
            root: root.to_path_buf(),
            flags: tsv(&root.join("config/flags.tsv"))
                .into_iter()
                .map(|r| (hex(&r[0]), hex(&r[1]), r[2].clone()))
                .collect(),
            names: tsv(&root.join("config/names.tsv"))
                .into_iter()
                .map(|r| (r[0].clone(), hex(&r[1])))
                .collect(),
        }
    }

    fn run(mut c: Command, limit: u64) -> Result<(), String> {
        let mut p = c
            .stdin(Stdio::null())
            .stdout(Stdio::null())
            .spawn()
            .map_err(|e| {
                let tool = c.get_program().to_string_lossy().into_owned();
                format!("{tool}: {e}. Run `make toolchain`")
            })?;
        let t = Instant::now();
        loop {
            if let Some(s) = p.try_wait().map_err(|e| e.to_string())? {
                return if s.success() {
                    Ok(())
                } else {
                    Err("error".into())
                };
            }
            if t.elapsed() > Duration::from_secs(limit) {
                let _ = p.kill();
                let _ = p.wait();
                return Err("time limit".into());
            }
            std::thread::sleep(Duration::from_micros(500));
        }
    }

    fn flags(&self, start: u32) -> &str {
        self.flags
            .iter()
            .rev()
            .find(|f| (f.0..f.1).contains(&start))
            .map_or("-O1", |f| &f.2)
    }

    /// Compiles C text. `stem` is the path of the work files without an extension.
    pub fn compile(&self, start: u32, text: &str, stem: &Path) -> Result<Vec<u8>, String> {
        self.preprocess(&self.symbols.plain(text), stem)?;
        self.translate(start, stem)
    }

    /// Makes `<stem>.i` from C text.
    pub fn preprocess(&self, text: &str, stem: &Path) -> Result<(), String> {
        let at = |e: &str| stem.with_extension(e);
        fs::write(at("c"), text).map_err(|e| e.to_string())?;
        let err = fs::File::create(at("err")).map_err(|e| e.to_string())?;
        let mut c = Command::new("/usr/bin/cc");
        c.args(["-E", "-P", "-undef", "-nostdinc", "-Iinclude", "-Ibuild"])
            .args(["-include", "build/names.h"])
            .arg(at("c"))
            .arg("-o")
            .arg(at("i"))
            .current_dir(&self.root)
            .stderr(err);
        Self::run(c, 20).map_err(|e| format!("preprocess: {}", message(&at("err"), " error: ", e)))
    }

    /// Makes `<stem>.o` from `<stem>.i`.
    pub fn translate(&self, start: u32, stem: &Path) -> Result<Vec<u8>, String> {
        let at = |e: &str| stem.with_extension(e);
        let flags = self.flags(start);
        let err = fs::File::create(at("err")).map_err(|e| e.to_string())?;
        let mut c = Command::new(self.root.join("build/gcc-powerpc/cc1"));
        c.arg("-quiet")
            .args(flags.split_whitespace())
            .arg(at("i"))
            .arg("-o")
            .arg(at("s"))
            .stderr(err);
        Self::run(c, 10).map_err(|e| {
            let log = fs::read_to_string(at("err")).unwrap_or_default();
            let first = log
                .lines()
                .find(|l| !l.contains("warning") && l.contains(": ") && !l.contains("In function"))
                .unwrap_or(&e);
            let first = first.rsplit(".i:").next().unwrap_or("");
            let first = first.split_once(": ").map_or(first, |x| x.1);
            let hint = if first.contains("undeclared") {
                ". No row in config/symbols or config/banks.tsv and no included header has this name"
            } else {
                ""
            };
            format!("compile: {first}{hint}")
        })?;
        let mut c = Command::new(
            self.root
                .join("build/toolchain/powerpc-eabi/bin/powerpc-eabi-as"),
        );
        c.args(["-mregnames", "-m603"])
            .arg(at("s"))
            .arg("-o")
            .arg(at("o"))
            .stderr(fs::File::create(at("err")).map_err(|e| e.to_string())?);
        Self::run(c, 10).map_err(|e| format!("assemble: {}", message(&at("err"), "Error: ", e)))?;
        fs::read(at("o")).map_err(|e| e.to_string())
    }

    pub fn compare(
        &self,
        w: &World,
        start: u32,
        end: u32,
        object: Vec<u8>,
    ) -> Result<Outcome, String> {
        matching::compare(&w.rom, object, self.names.clone(), start, end)
    }
}

/// Names the kind of the first difference.
pub fn cause(start: u32, r: &Outcome) -> (usize, String) {
    let rows = matching::align(start, r);
    let bad = rows.iter().filter(|x| !x.2).count();
    let op = |w: &[u32], k: usize| {
        let t = matching::line(start, k, w[k]);
        t.split(' ').next().unwrap_or("").to_string()
    };
    if bad == 0 {
        let why = if r.notes.is_empty() {
            "target"
        } else {
            "constant"
        };
        return (0, why.into());
    }
    let ops = |w: &[u32]| (0..w.len()).map(|k| op(w, k)).collect::<Vec<_>>();
    let (a, b) = (ops(&r.theirs), ops(&r.ours));
    if a == b {
        return (bad, "registers".into());
    }
    let (mut x, mut y) = (a.clone(), b.clone());
    x.sort();
    y.sort();
    if x == y {
        return (bad, "order".into());
    }
    let first = rows
        .iter()
        .find(|x| match (x.0, x.1) {
            (Some(p), Some(q)) => a[p] != b[q],
            _ => true,
        })
        .unwrap();
    let left = first.0.map_or("-", |p| &a[p]);
    let right = first.1.map_or("-", |q| &b[q]);
    (bad, format!("{left} | {right}"))
}

/// Compiles C text and compares it with the ROM from `start` to `end`.
pub fn compare_one(w: &World, t: &Tools, start: u32, end: u32, text: &str, stem: &Path) -> Row {
    let mut row = Row {
        status: String::new(),
        bad: (end - start) as usize / 4,
        ..matched(start, end)
    };
    match t
        .compile(start, text, stem)
        .and_then(|o| t.compare(w, start, end, o))
    {
        Ok(r) if r.is_match() => {
            row.status = "match".into();
            row.bad = 0;
        }
        Ok(r) => {
            row.status = "differs".into();
            (row.bad, row.cause) = cause(start, &r);
        }
        Err(e) => {
            row.status = "error".into();
            row.cause = e;
        }
    }
    row
}

pub fn matched(start: u32, end: u32) -> Row {
    Row {
        start,
        status: "match".into(),
        bad: 0,
        lines: (end - start) as usize / 4,
        cause: String::new(),
    }
}

pub fn parallel<T: Send, U: Send>(list: Vec<T>, f: &(dyn Fn(T) -> U + Sync)) -> Vec<U> {
    let n = list.len();
    let jobs = std::thread::available_parallelism().map_or(4, usize::from);
    let list: Vec<Mutex<Option<T>>> = list.into_iter().map(|x| Mutex::new(Some(x))).collect();
    let out: Vec<Mutex<Option<U>>> = (0..n).map(|_| Mutex::new(None)).collect();
    let next = AtomicUsize::new(0);
    std::thread::scope(|s| {
        for _ in 0..jobs {
            s.spawn(|| {
                loop {
                    let k = next.fetch_add(1, Ordering::Relaxed);
                    if k >= n {
                        break;
                    }
                    let x = list[k].lock().unwrap().take().unwrap();
                    *out[k].lock().unwrap() = Some(f(x));
                }
            });
        }
    });
    out.into_iter()
        .map(|x| x.into_inner().unwrap().unwrap())
        .collect()
}

/// Compiles the sources in `src/main` and compares them with the ROM.
pub fn sources(w: &World, root: &Path) -> Vec<Row> {
    let dir = root.join("build/match");
    fs::create_dir_all(&dir).unwrap();
    let tools = Tools::load(root);
    let list = names::sources(root, "main");
    parallel(list, &|a| {
        let text = fs::read_to_string(names::source(root, "main", a)).unwrap();
        let end = w.source_end(a);
        let proof = tools.proof(w, a, a, &text);
        let stem = dir.join(format!("{a:08X}"));
        let same = fs::read_to_string(stem.with_extension("c"))
            .is_ok_and(|c| c == tools.symbols.plain(&text))
            && stem.with_extension("o").exists();
        if same && tools.is_proven(&proof) {
            return matched(a, end);
        }
        let row = compare_one(w, &tools, a, end, &text, &stem);
        if row.status == "match" {
            let _ = fs::write(proof, "");
        }
        row
    })
}

/// True when each source in `src/main` is equal to the ROM.
pub fn verify(w: &World, root: &Path) -> bool {
    let rows = sources(w, root);
    let bad: Vec<&Row> = rows.iter().filter(|r| r.status != "match").collect();
    for r in &bad {
        let name = names::label(root, r.start);
        println!("{name}: {} {}/{} {}", r.status, r.bad, r.lines, r.cause);
    }
    println!("{} of {} sources match", rows.len() - bad.len(), rows.len());
    bad.is_empty()
}
