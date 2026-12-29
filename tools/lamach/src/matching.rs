//! Compares a compiled object with the ROM, and shows aligned differences.

use crate::ppc::decode;
use crate::rom::Rom;
use std::collections::{BTreeMap, BTreeSet, HashMap};
use std::ops::{Bound, Range};

struct Section {
    name: String,
    kind: u32,
    offset: usize,
    size: usize,
    link: usize,
    info: usize,
    align: u32,
}

struct Object {
    bytes: Vec<u8>,
    sections: Vec<Section>,
    /// Addresses of the names that do not contain one.
    names: BTreeMap<String, u32>,
}

/// A named function or variable that the object code refers to.
pub struct Symbol {
    pub offset: u32,
    pub kind: u8,
    pub name: String,
    pub addend: u32,
}

struct Reloc {
    offset: usize,
    kind: u8,
    name: String,
    addend: u32,
    /// Address named by the symbol, or a section number and offset for a local constant.
    target: Result<u32, (usize, u32)>,
}

impl Object {
    fn u32(&self, o: usize) -> u32 {
        u32::from_be_bytes(self.bytes[o..o + 4].try_into().unwrap())
    }

    fn u16(&self, o: usize) -> usize {
        usize::from(u16::from_be_bytes(self.bytes[o..o + 2].try_into().unwrap()))
    }

    fn string(&self, table: usize, at: u32) -> String {
        let s = &self.bytes[self.sections[table].offset + at as usize..];
        String::from_utf8_lossy(&s[..s.iter().position(|&b| b == 0).unwrap()]).into_owned()
    }

    fn parse(bytes: Vec<u8>, names: BTreeMap<String, u32>) -> Object {
        let mut o = Object {
            bytes,
            sections: vec![],
            names,
        };
        let (table, count, names) = (o.u32(32) as usize, o.u16(48), o.u16(50));
        let field = |o: &Object, k: usize, f: usize| o.u32(table + k * 40 + f * 4) as usize;
        o.sections = (0..count)
            .map(|k| Section {
                name: String::new(),
                kind: field(&o, k, 1) as u32,
                offset: field(&o, k, 4),
                size: field(&o, k, 5),
                link: field(&o, k, 6),
                info: field(&o, k, 7),
                align: field(&o, k, 8) as u32,
            })
            .collect();
        for k in 0..count {
            o.sections[k].name = o.string(names, field(&o, k, 0) as u32);
        }
        o
    }

    fn section(&self, name: &str) -> Option<usize> {
        self.sections.iter().position(|s| s.name == name)
    }

    fn data(&self, k: usize) -> &[u8] {
        let s = &self.sections[k];
        if s.kind == 8 {
            &[]
        } else {
            &self.bytes[s.offset..s.offset + s.size]
        }
    }

    /// Place and address of the variables that the object defines.
    fn variables(&self) -> Vec<((usize, u32), u32)> {
        let mut out = Vec::new();
        for s in self.sections.iter().filter(|s| s.kind == 2) {
            for at in (s.offset..s.offset + s.size).step_by(16) {
                let name = self.string(s.link, self.u32(at));
                let home = self.u16(at + 14);
                let address = name.strip_prefix("dat_").filter(|h| h.len() == 8);
                if let Some(a) = address.and_then(|h| u32::from_str_radix(h, 16).ok())
                    && home != 0
                    && home < self.sections.len()
                {
                    out.push(((home, self.u32(at + 4)), a));
                }
            }
        }
        out
    }

    /// Places of the pointers in the data.
    fn pointers(&self) -> Vec<(usize, u32)> {
        let data = |k: &usize| matches!(self.sections[*k].name.as_str(), ".rodata" | ".data");
        let tables = self
            .sections
            .iter()
            .filter(|s| s.kind == 4 && data(&s.info));
        tables
            .flat_map(|s| {
                let list = (s.offset..s.offset + s.size).step_by(12);
                list.map(|at| (s.info, self.u32(at)))
            })
            .collect()
    }

    fn relocs(&self, of: usize) -> Result<Vec<Reloc>, String> {
        let mut out = Vec::new();
        for s in self.sections.iter().filter(|s| s.kind == 4 && s.info == of) {
            let symbols = &self.sections[s.link];
            for at in (s.offset..s.offset + s.size).step_by(12) {
                let info = self.u32(at + 4);
                let addend = self.u32(at + 8);
                let sym = symbols.offset + 16 * (info >> 8) as usize;
                let (name, value, home) = (
                    self.string(symbols.link, self.u32(sym)),
                    self.u32(sym + 4),
                    self.u16(sym + 14),
                );
                let named = name
                    .strip_prefix("fn_")
                    .or(name.strip_prefix("dat_"))
                    .map(|h| h.split_once("__").map_or(h, |x| x.0))
                    .and_then(|h| u32::from_str_radix(h, 16).ok())
                    .or(self.names.get(&name).copied());
                let target = match named {
                    Some(a) => Ok(a.wrapping_add(addend)),
                    None if home != 0 && home < self.sections.len() => {
                        Err((home, value.wrapping_add(addend)))
                    }
                    None => return Err(format!("symbol {name} has no address")),
                };
                out.push(Reloc {
                    offset: self.u32(at) as usize,
                    kind: info as u8,
                    name,
                    addend,
                    target,
                });
            }
        }
        Ok(out)
    }
}

pub fn symbols(object: Vec<u8>, names: BTreeMap<String, u32>) -> Result<Vec<Symbol>, String> {
    let o = Object::parse(object, names);
    let text = o.section(".text").ok_or("no .text")?;
    Ok(o.relocs(text)?
        .into_iter()
        .filter(|r| r.target.is_ok())
        .map(|r| Symbol {
            offset: r.offset as u32,
            kind: r.kind,
            name: r.name,
            addend: r.addend,
        })
        .collect())
}

pub struct Outcome {
    pub ours: Vec<u32>,
    pub theirs: Vec<u32>,
    pub notes: Vec<String>,
    /// Section, offset and ROM address of each constant.
    pub places: Vec<(usize, u32, u32)>,
}

impl Outcome {
    pub fn is_match(&self) -> bool {
        self.ours == self.theirs && self.notes.is_empty()
    }
}

/// Puts the ROM addresses into the object code of the function at `start`.
pub fn compare(
    rom: &Rom,
    object: Vec<u8>,
    names: BTreeMap<String, u32>,
    start: u32,
    end: u32,
) -> Result<Outcome, String> {
    let o = Object::parse(object, names);
    let text = o.section(".text").ok_or("no .text")?;
    let relocs = o.relocs(text)?;
    part(rom, &o, &relocs, start, end, 0..o.data(text).len())
}

/// True when the instruction at `k`, or the first one that uses the address it makes, loads a float.
fn loads_float(words: &[u32], k: usize) -> bool {
    let Some(&word) = words.get(k) else {
        return false;
    };
    let to = word >> 21 & 31;
    match word >> 26 {
        48 => true,
        14 => {
            let mut uses = words[k + 1..]
                .iter()
                .take(12)
                .filter(|w| (32..=55).contains(&(*w >> 26)) && *w >> 16 & 31 == to)
                .peekable();
            uses.peek().is_some_and(|w| *w >> 26 == 48) && uses.all(|w| w & 0xFFFF == 0)
        }
        _ => false,
    }
}

fn part(
    rom: &Rom,
    o: &Object,
    relocs: &[Reloc],
    start: u32,
    end: u32,
    range: Range<usize>,
) -> Result<Outcome, String> {
    let text = o.section(".text").ok_or("no .text")?;
    let mut everywhere: BTreeSet<(usize, u32)> =
        relocs.iter().filter_map(|r| r.target.err()).collect();
    everywhere.extend(o.variables().into_iter().map(|v| v.0));
    let pointers: BTreeSet<(usize, u32)> = o.pointers().into_iter().collect();
    everywhere.extend(&pointers);
    let relocs: Vec<&Reloc> = relocs
        .iter()
        .filter(|r| range.contains(&r.offset))
        .collect();
    let mut ours: Vec<u32> = o.data(text)[range.clone()]
        .as_chunks::<4>()
        .0
        .iter()
        .map(|c| u32::from_be_bytes(*c))
        .collect();
    let theirs: Vec<u32> = (start..end)
        .step_by(4)
        .map(|a| rom.word(a).unwrap())
        .collect();
    let mut notes = Vec::new();
    let ours_words = ours.clone();

    // The ROM word at the same place tells where the linker put each local constant.
    let mut halves: BTreeMap<(usize, u32), (Option<u32>, Option<u32>)> = BTreeMap::new();
    for r in &relocs {
        if let Err(key) = r.target {
            let at = (r.offset - range.start) / 4;
            let word = theirs.get(at).copied().unwrap_or(0) & 0xFFFF;
            let slot = halves.entry(key).or_default();
            match r.kind {
                6 => slot.0 = Some(word),
                4 => slot.1 = Some(word),
                _ => {}
            }
        }
    }
    let full = |h: &(Option<u32>, Option<u32>)| {
        Some((h.0? << 16).wrapping_add_signed(i32::from(h.1? as u16 as i16)))
    };
    let mut places: BTreeMap<(usize, u32), u32> = BTreeMap::new();
    for (&key, half) in &halves {
        if key.0 == text {
            let at = key.1.wrapping_sub(range.start as u32);
            places.insert(key, start.wrapping_add(at));
            continue;
        }
        let Some(place) = full(half) else { continue };
        let data = o.data(key.0);
        // A float before a double has padding in our object, but not always in the ROM.
        let next = everywhere
            .range((Bound::Excluded(key), Bound::Unbounded))
            .next()
            .filter(|n| n.0 == key.0);
        let ours = next
            .map_or(data.len() as u32, |n| n.1)
            .saturating_sub(key.1);
        let other = next.is_some_and(|n| !halves.contains_key(n));
        let gap = next
            .and_then(|n| full(halves.get(n)?))
            .map_or(ours, |p| p.wrapping_sub(place));
        let mut size = if gap > 0 { ours.min(gap) } else { ours } as usize;
        if pointers.contains(&key) {
            size = 0;
        }
        // The code loads a float, or the next constant belongs to another function: the last four bytes can be padding.
        let float = relocs.iter().any(|r| {
            r.target.err() == Some(key) && loads_float(&ours_words, (r.offset - range.start) / 4)
        });
        if (other || float)
            && size == 8
            && data.get(key.1 as usize + 4..key.1 as usize + 8) == Some(&[0; 4])
            && rom.word(place + 4) != Some(0)
        {
            size = 4;
        }
        let Some(want) = data.get(key.1 as usize..key.1 as usize + size) else {
            continue;
        };
        let have: Option<&[u8]> = Rom::offset(place).and_then(|p| rom.crom.get(p..p + want.len()));
        if have == Some(want) {
            places.insert(key, place);
        } else {
            notes.push(format!(
                "constant {}+{:X} is not at {place:08X}",
                o.sections[key.0].name, key.1
            ));
        }
    }

    for r in relocs {
        let Some(word) = ours.get_mut((r.offset - range.start) / 4) else {
            continue;
        };
        let a = match r.target {
            Ok(a) => a,
            Err(key) => match places.get(&key) {
                Some(&a) => a,
                None => continue,
            },
        };
        let here = start + ((r.offset - range.start) as u32 & !3);
        *word = match r.kind {
            4 => *word & 0xFFFF_0000 | a & 0xFFFF,
            5 => *word & 0xFFFF_0000 | a >> 16,
            6 => *word & 0xFFFF_0000 | a.wrapping_add(0x8000) >> 16,
            10 => *word & 0xFC00_0003 | a.wrapping_sub(here) & 0x03FF_FFFC,
            11 => *word & 0xFFFF_0003 | a.wrapping_sub(here) & 0xFFFC,
            1 => a,
            26 => a.wrapping_sub(here),
            k => return Err(format!("relocation type {k}")),
        };
    }
    let places = places
        .iter()
        .filter(|p| p.0.0 != text)
        .map(|(k, &a)| (k.0, k.1, a))
        .collect();
    Ok(Outcome {
        ours,
        theirs,
        notes,
        places,
    })
}

pub fn line(start: u32, k: usize, w: u32) -> String {
    let a = start + 4 * k as u32;
    let label = |t: u32| format!("{t:X}");
    decode(a, w).map_or(format!(".long {w:08X}"), |i| i.text(&label, None))
}

/// Text that ignores branch distance, so moved code still aligns.
pub fn shape(start: u32, k: usize, w: u32) -> String {
    let near = |t: u32| {
        if t.abs_diff(start) < 0x8000 {
            "near".into()
        } else {
            format!("{t:X}")
        }
    };
    decode(start + 4 * k as u32, w).map_or(format!("{w:08X}"), |i| i.text(&near, None))
}

/// Lines of the original beside ours. The flag tells that they are the same.
pub type Row = (Option<usize>, Option<usize>, bool);

pub fn align(start: u32, r: &Outcome) -> Vec<Row> {
    // Equal texts get equal numbers, so that the comparisons below are fast.
    let mut numbers: HashMap<String, usize> = HashMap::new();
    let mut number = |s: String| {
        let n = numbers.len();
        *numbers.entry(s).or_insert(n)
    };
    let mut read = |words: &[u32]| -> (Vec<usize>, Vec<usize>) {
        words
            .iter()
            .enumerate()
            .map(|(k, &w)| {
                let s = shape(start, k, w);
                let op = number(s.split(' ').next().unwrap_or("").to_string());
                (number(s), op)
            })
            .unzip()
    };
    let (a, ao) = read(&r.theirs);
    let (b, bo) = read(&r.ours);
    let (n, m) = (a.len(), b.len());
    let mut cost = vec![vec![0u32; m + 1]; n + 1];
    for i in 0..=n {
        for j in 0..=m {
            if i == 0 || j == 0 {
                cost[i][j] = 3 * (i + j) as u32;
                continue;
            }
            let same = if a[i - 1] == b[j - 1] {
                0
            } else if ao[i - 1] == bo[j - 1] {
                2
            } else {
                7
            };
            cost[i][j] = (cost[i - 1][j - 1] + same)
                .min(cost[i - 1][j] + 3)
                .min(cost[i][j - 1] + 3);
        }
    }
    let (mut i, mut j) = (n, m);
    let mut rows = Vec::new();
    while i > 0 || j > 0 {
        if i > 0 && j > 0 {
            let same = if a[i - 1] == b[j - 1] {
                0
            } else if ao[i - 1] == bo[j - 1] {
                2
            } else {
                7
            };
            if cost[i][j] == cost[i - 1][j - 1] + same {
                rows.push((Some(i - 1), Some(j - 1), same == 0));
                (i, j) = (i - 1, j - 1);
                continue;
            }
        }
        if i > 0 && cost[i][j] == cost[i - 1][j] + 3 {
            rows.push((Some(i - 1), None, false));
            i -= 1;
        } else {
            rows.push((None, Some(j - 1), false));
            j -= 1;
        }
    }
    rows.reverse();
    rows
}

pub fn show(start: u32, r: &Outcome, all: bool) -> (usize, String) {
    let rows = align(start, r);
    let bad = rows.iter().filter(|x| !x.2).count();
    let mut out = String::new();
    let mut skipped = false;
    for (k, &(x, y, same)) in rows.iter().enumerate() {
        let near = rows[k.saturating_sub(2)..(k + 3).min(rows.len())]
            .iter()
            .any(|q| !q.2);
        if !(all || near) {
            skipped = true;
            continue;
        }
        if skipped {
            out.push_str("   ...\n");
            skipped = false;
        }
        let left = x.map_or(String::new(), |q| line(start, q, r.theirs[q]));
        let right = y.map_or(String::new(), |q| line(start, q, r.ours[q]));
        let at = x.map_or("     ".into(), |q| format!("{:5X}", start + 4 * q as u32));
        let mark = if same { ' ' } else { '|' };
        out.push_str(&format!("{at} {left:<34}{mark} {right}\n"));
    }
    (bad, out)
}

/// Bytes of an object section and the address where the ROM holds them.
pub struct Piece {
    pub section: String,
    pub offset: u32,
    pub size: u32,
    pub address: u32,
    /// Alignment of the section.
    pub align: u32,
}

/// The pieces of an object, the symbols that its code uses, and the variables that it defines.
pub type Pieces = (Vec<Piece>, Vec<Symbol>, Vec<u32>);

/// Places the constants and the variables of an object. The code gives the address of each constant,
/// and the name gives the address of each variable.
pub fn pieces(
    rom: &Rom,
    object: Vec<u8>,
    names: BTreeMap<String, u32>,
    start: u32,
    end: u32,
) -> Result<Pieces, String> {
    let o = Object::parse(object, names);
    let text = o.section(".text").ok_or("no .text")?;
    let relocs = o.relocs(text)?;
    let out = part(rom, &o, &relocs, start, end, 0..o.data(text).len())?;
    let mut anchors: BTreeMap<(usize, u32), u32> = BTreeMap::new();
    let mut defines = Vec::new();
    for (section, offset, address) in out.places {
        anchors.insert((section, offset), address);
    }
    for (place, a) in o.variables() {
        anchors.insert(place, a);
        defines.push(a);
    }
    let mut pieces = Vec::new();
    for (k, s) in o.sections.iter().enumerate() {
        if !matches!(s.name.as_str(), ".rodata" | ".data" | ".bss") || s.size == 0 {
            continue;
        }
        let mine: Vec<(u32, u32)> = anchors
            .range((k, 0)..(k + 1, 0))
            .map(|(key, &a)| (key.1, a))
            .collect();
        let mut from = 0;
        for (n, &(offset, address)) in mine.iter().enumerate() {
            let next = mine.get(n + 1);
            if next.is_some_and(|x| x.1.wrapping_sub(x.0) == address.wrapping_sub(offset)) {
                continue;
            }
            let mut to = next.map_or(s.size as u32, |x| x.0);
            let address = address.wrapping_sub(offset - from);
            // Padding in front of a double, which the ROM does not have at this place.
            let over = next.map_or(0, |x| (address + to - from).saturating_sub(x.1));
            let other = next.is_some() && rom.word(address + to - from - 4) != Some(0);
            if (over == 4 || other) && o.data(k)[to as usize - 4..to as usize] == [0; 4] {
                to -= 4;
            }
            pieces.push(Piece {
                section: s.name.clone(),
                offset: from,
                size: to - from,
                address,
                align: s.align,
            });
            from = next.map_or(to, |x| x.0);
        }
        if mine.is_empty() {
            return Err(format!("no address for {}", s.name));
        }
    }
    let used = relocs
        .into_iter()
        .filter(|r| r.target.is_ok())
        .map(|r| Symbol {
            offset: r.offset as u32,
            kind: r.kind,
            name: r.name,
            addend: r.addend,
        })
        .collect();
    Ok((pieces, used, defines))
}
