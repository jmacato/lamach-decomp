//! 68000 instruction lengths and control flow. Text comes from GNU objdump in the split stage.

use std::collections::{BTreeMap, BTreeSet};

#[derive(Clone, Copy, PartialEq, Eq, Debug)]
pub enum Flow {
    Next,
    Call(u32),
    CallIndirect,
    Jump(u32),
    JumpIndirect,
    Branch(u32),
    Return,
}

#[derive(Clone, Copy, Debug)]
pub struct Insn {
    pub addr: u32,
    pub len: u32,
    pub flow: Flow,
}

const DATA: u16 = 1;
const MEMORY: u16 = 2;
const CONTROL: u16 = 4;
const ALTERABLE: u16 = 8;

struct Reader<'a> {
    code: &'a dyn Fn(u32) -> Option<u16>,
    start: u32,
    at: u32,
}

impl Reader<'_> {
    fn next(&mut self) -> Option<u16> {
        let w = (self.code)(self.at)?;
        self.at += 2;
        Some(w)
    }

    /// Consumes the extension words of an effective address. `want` lists the required classes.
    fn ea(&mut self, field: u16, size: u16, want: u16) -> Option<Option<u32>> {
        let (mode, reg) = (field >> 3 & 7, field & 7);
        let class = match (mode, reg) {
            (0, _) => DATA | ALTERABLE,
            (1, _) => ALTERABLE,
            (2, _) | (5, _) | (6, _) | (7, 0 | 1) => DATA | MEMORY | CONTROL | ALTERABLE,
            (3 | 4, _) => DATA | MEMORY | ALTERABLE,
            (7, 2 | 3) => DATA | MEMORY | CONTROL,
            (7, 4) => DATA | MEMORY,
            _ => return None,
        };
        if class & want != want || (mode == 1 && size == 0) {
            return None;
        }
        let here = self.at;
        Some(match (mode, reg) {
            (5, _) => {
                self.next()?;
                None
            }
            (6, _) | (7, 3) => {
                if self.next()? & 0x0700 != 0 {
                    return None;
                }
                None
            }
            (7, 0) => Some(self.next()? as i16 as i32 as u32),
            (7, 1) => Some(u32::from(self.next()?) << 16 | u32::from(self.next()?)),
            (7, 2) => Some(here.wrapping_add_signed(i32::from(self.next()? as i16))),
            (7, 4) => {
                let w = self.next()?;
                if size == 0 && w > 0xFF {
                    return None;
                }
                if size == 2 {
                    self.next()?;
                }
                None
            }
            _ => None,
        })
    }
}

pub fn decode(code: &dyn Fn(u32) -> Option<u16>, addr: u32) -> Option<Insn> {
    let mut r = Reader {
        code,
        start: addr,
        at: addr,
    };
    let flow = body(&mut r)?;
    Some(Insn {
        addr,
        len: r.at - r.start,
        flow,
    })
}

fn body(r: &mut Reader) -> Option<Flow> {
    let w = r.next()?;
    let (size, field) = (w >> 6 & 3, w & 0x3F);
    let (mode, high) = (w >> 3 & 7, w >> 9 & 7);
    let dalt = DATA | ALTERABLE;
    match w >> 12 {
        0 => {
            if matches!(w, 0x003C | 0x007C | 0x023C | 0x027C | 0x0A3C | 0x0A7C) {
                let v = r.next()?;
                return (w & 0x40 != 0 || v < 0x100).then_some(Flow::Next);
            }
            if w & 0x100 != 0 {
                if mode == 1 {
                    r.next()?;
                } else {
                    r.ea(field, 0, if size == 0 { DATA } else { dalt })?;
                }
                return Some(Flow::Next);
            }
            match high {
                4 => {
                    if r.next()? > 0xFF {
                        return None;
                    }
                    if field == 0x3C {
                        return None;
                    }
                    r.ea(field, 0, if size == 0 { DATA } else { dalt })?;
                }
                7 => return None,
                _ => {
                    if size == 3 {
                        return None;
                    }
                    r.ea(0x3C, size, DATA)?;
                    r.ea(field, size, dalt)?;
                }
            }
        }
        1..=3 => {
            let size = [0, 0, 2, 1][usize::from(w >> 12)];
            r.ea(field, size, 0)?;
            let to = (w >> 3 & 0x38) | high;
            if to >> 3 == 1 {
                if size == 0 {
                    return None;
                }
            } else {
                r.ea(to, size, dalt)?;
            }
        }
        4 => return line4(r, w),
        5 => {
            if size == 3 {
                if mode == 1 {
                    let base = r.at;
                    let t = base.wrapping_add_signed(i32::from(r.next()? as i16));
                    return (t & 1 == 0).then_some(Flow::Branch(t));
                }
                r.ea(field, 0, dalt)?;
            } else {
                r.ea(field, size, ALTERABLE)?;
            }
        }
        6 => {
            let base = r.at;
            let d = match w & 0xFF {
                0 => i32::from(r.next()? as i16),
                0xFF => return None,
                d => i32::from(d as u8 as i8),
            };
            let t = base.wrapping_add_signed(d);
            if t & 1 != 0 {
                return None;
            }
            return Some(match w >> 8 & 15 {
                0 => Flow::Jump(t),
                1 => Flow::Call(t),
                _ => Flow::Branch(t),
            });
        }
        7 => {
            if w & 0x100 != 0 {
                return None;
            }
        }
        8 | 0xC => {
            if size == 3 {
                r.ea(field, 1, DATA)?;
            } else if w & 0x100 != 0 && mode <= 1 {
                let ok = size == 0 || (w >> 12 == 0xC && matches!(w >> 3 & 0x1F, 8 | 9 | 17));
                return ok.then_some(Flow::Next);
            } else if w & 0x100 != 0 {
                r.ea(field, size, DATA | MEMORY | ALTERABLE)?;
            } else {
                r.ea(field, size, DATA)?;
            }
        }
        9 | 0xD => {
            if size == 3 {
                r.ea(field, 1 + (w >> 8 & 1), 0)?;
            } else if w & 0x100 != 0 && mode <= 1 {
                return Some(Flow::Next);
            } else if w & 0x100 != 0 {
                r.ea(field, size, DATA | MEMORY | ALTERABLE)?;
            } else {
                r.ea(field, size, 0)?;
            }
        }
        0xB => {
            if size == 3 {
                r.ea(field, 1 + (w >> 8 & 1), 0)?;
            } else if w & 0x100 != 0 {
                if mode != 1 {
                    r.ea(field, size, dalt)?;
                }
            } else {
                r.ea(field, size, 0)?;
            }
        }
        0xE => {
            if size == 3 {
                if w & 0x800 != 0 {
                    return None;
                }
                r.ea(field, 1, DATA | MEMORY | ALTERABLE)?;
            }
        }
        _ => return None,
    }
    Some(Flow::Next)
}

fn line4(r: &mut Reader, w: u16) -> Option<Flow> {
    let (size, field, mode) = (w >> 6 & 3, w & 0x3F, w >> 3 & 7);
    let dalt = DATA | ALTERABLE;
    match w {
        0x4E70 | 0x4E71 | 0x4E76 => return Some(Flow::Next),
        0x4E72 => {
            r.next()?;
            return Some(Flow::Next);
        }
        0x4E73 | 0x4E75 | 0x4E77 => return Some(Flow::Return),
        0x4E40..=0x4E4F | 0x4E58..=0x4E6F => return Some(Flow::Next),
        0x4E50..=0x4E57 => {
            r.next()?;
            return Some(Flow::Next);
        }
        _ => {}
    }
    if w & 0x100 != 0 {
        match size {
            3 => r.ea(field, 2, CONTROL)?,
            2 => r.ea(field, 1, DATA)?,
            _ => return None,
        };
        return Some(Flow::Next);
    }
    match (w >> 8 & 15, size) {
        (0, 3) => r.ea(field, 1, dalt)?,
        (4 | 6, 3) => r.ea(field, 1, DATA)?,
        (0 | 2 | 4 | 6 | 10, 0..=2) | (10, 3) => {
            if w == 0x4AFC {
                return None;
            }
            r.ea(field, size % 3, dalt)?
        }
        (8, 0) => r.ea(field, 0, dalt)?,
        (8, 1) if mode == 0 => None,
        (8, 1) => r.ea(field, 2, CONTROL)?,
        (8, 2 | 3) if mode == 0 => None,
        (8, 2 | 3) => {
            r.next()?;
            r.ea(
                field,
                2,
                if mode == 4 {
                    MEMORY
                } else {
                    CONTROL | ALTERABLE
                },
            )?
        }
        (12, 2 | 3) => {
            r.next()?;
            r.ea(field, 2, if mode == 3 { MEMORY } else { CONTROL })?
        }
        (14, 2) => {
            let t = r.ea(field, 2, CONTROL)?;
            return Some(t.map_or(Flow::CallIndirect, Flow::Call));
        }
        (14, 3) => {
            let t = r.ea(field, 2, CONTROL)?;
            return Some(t.map_or(Flow::JumpIndirect, Flow::Jump));
        }
        _ => return None,
    };
    Some(Flow::Next)
}

pub struct Program {
    pub insns: BTreeMap<u32, Insn>,
    pub starts: BTreeSet<u32>,
    pub refs: BTreeMap<u32, BTreeSet<u32>>,
    pub problems: Vec<String>,
}

/// Walks every path from `entries`. `jumps` gives the targets of each listed indirect jump.
pub fn walk(
    code: &dyn Fn(u32) -> Option<u16>,
    span: (u32, u32),
    entries: &BTreeSet<u32>,
    jumps: &BTreeMap<u32, Vec<u32>>,
) -> Program {
    let mut p = Program {
        insns: BTreeMap::new(),
        starts: entries.clone(),
        refs: BTreeMap::new(),
        problems: vec![],
    };
    let mut work: Vec<u32> = entries.iter().copied().collect();
    while let Some(mut pc) = work.pop() {
        while !p.insns.contains_key(&pc) {
            if !(span.0..span.1).contains(&pc) {
                p.problems.push(format!("{pc:06X} is outside the program"));
                break;
            }
            let Some(i) = decode(code, pc) else {
                p.problems.push(format!("{pc:06X} does not decode"));
                break;
            };
            p.insns.insert(pc, i);
            let mut go = |t: u32| {
                p.refs.entry(t).or_default().insert(pc);
                work.push(t);
            };
            match i.flow {
                Flow::Next => {}
                Flow::Call(t) => {
                    go(t);
                    p.starts.insert(t);
                }
                Flow::Branch(t) => go(t),
                Flow::Jump(t) => {
                    go(t);
                    break;
                }
                Flow::JumpIndirect | Flow::CallIndirect => {
                    match jumps.get(&pc) {
                        Some(ts) => ts.iter().for_each(|&t| go(t)),
                        None => p.problems.push(format!("{pc:06X} has no listed targets")),
                    }
                    if i.flow == Flow::JumpIndirect {
                        break;
                    }
                }
                Flow::Return => break,
            }
            pc += i.len;
        }
    }
    let mut end = 0;
    for i in p.insns.values() {
        if i.addr < end {
            p.problems
                .push(format!("{:06X} overlaps the instruction before it", i.addr));
        }
        end = i.addr + i.len;
    }
    p
}
