//! Control-flow walk of one function.

use crate::ppc::{Flow, Insn, decode};
use crate::rom::Rom;
use std::collections::{BTreeMap, BTreeSet};

#[derive(Clone, Debug)]
pub struct Table {
    pub addr: u32,
    pub targets: Vec<u32>,
    pub relative: bool,
    /// Entry count from the bounds compare, if the walk finds one.
    pub bound: Option<usize>,
}

impl Table {
    pub fn end(&self) -> u32 {
        self.addr + 4 * self.targets.len() as u32
    }
}

#[derive(Default)]
pub struct Func {
    pub start: u32,
    pub end: u32,
    pub insns: BTreeMap<u32, Insn>,
    pub tables: Vec<Table>,
    pub calls: BTreeSet<u32>,
    pub tails: BTreeSet<u32>,
    pub indirect_jumps: Vec<u32>,
    pub bad: Vec<u32>,
    pub falls_into: BTreeSet<u32>,
}

impl Func {
    /// Address ranges inside the function that no path reaches and no table owns.
    pub fn holes(&self) -> Vec<(u32, u32)> {
        let mut out: Vec<(u32, u32)> = Vec::new();
        for a in (self.start..self.end).step_by(4) {
            if self.insns.contains_key(&a)
                || self.tables.iter().any(|t| (t.addr..t.end()).contains(&a))
            {
                continue;
            }
            match out.last_mut() {
                Some(l) if l.1 == a => l.1 = a + 4,
                _ => out.push((a, a + 4)),
            }
        }
        out
    }

    pub fn successors(&self, i: &Insn) -> Vec<u32> {
        let next = i.addr + 4;
        match i.flow() {
            Flow::Next | Flow::Call(_) | Flow::CallIndirect | Flow::ReturnIf => vec![next],
            Flow::Jump(t) => vec![t],
            Flow::Branch(t) => vec![next, t],
            Flow::JumpIndirect => self
                .tables
                .iter()
                .filter(|t| t.addr == next || !t.relative)
                .flat_map(|t| t.targets.clone())
                .collect(),
            Flow::Return | Flow::Rfi => vec![],
        }
    }
}

/// Reads the jump table that GCC puts directly after `bctr`.
fn inline_table(rom: &Rom, insns: &BTreeMap<u32, Insn>, at: u32, limit: u32) -> Option<Table> {
    let base = at + 4;
    let all: Vec<&Insn> = insns.values().collect();
    let back: Vec<&Insn> = insns
        .range(at.saturating_sub(64)..at)
        .map(|(_, i)| i)
        .collect();
    let anchored = all.windows(2).any(|w| {
        w[0].name() == "addis"
            && w[0].ra() == 0
            && w[1].name() == "addi"
            && w[1].ra() == w[0].rd()
            && (w[0].ui() << 16).wrapping_add_signed(w[1].si()) == base
    });
    if !anchored {
        return None;
    }
    let bound = back
        .iter()
        .rev()
        .find(|i| i.name() == "cmplwi")
        .map(|i| i.ui() as usize + 1);
    let mut targets = Vec::new();
    let mut first = limit;
    let mut at = base;
    while at < first {
        let t = base.wrapping_add(rom.word(at)?);
        if t & 3 != 0 || t <= base || t >= limit {
            break;
        }
        first = first.min(t);
        targets.push(t);
        at += 4;
    }
    Some(Table {
        addr: base,
        targets,
        relative: true,
        bound,
    })
}

/// Walks every path from `start`. `starts` holds other function entries, `tables` listed absolute tables.
pub fn walk(
    rom: &Rom,
    start: u32,
    limit: u32,
    starts: &BTreeSet<u32>,
    tables: &BTreeMap<u32, Table>,
) -> Func {
    let mut f = Func {
        start,
        end: start,
        ..Func::default()
    };
    let mut work = vec![start];
    while let Some(mut pc) = work.pop() {
        loop {
            if f.insns.contains_key(&pc) {
                break;
            }
            if pc != start && starts.contains(&pc) {
                f.falls_into.insert(pc);
                break;
            }
            let Some(i) = rom.word(pc).and_then(|w| decode(pc, w)) else {
                f.bad.push(pc);
                break;
            };
            f.insns.insert(pc, i);
            f.end = f.end.max(pc + 4);
            let mut go = |f: &mut Func, t: u32| {
                if t < start || t >= limit || (t != start && starts.contains(&t)) {
                    f.tails.insert(t);
                } else {
                    work.push(t);
                }
            };
            match i.flow() {
                Flow::Next | Flow::CallIndirect | Flow::ReturnIf => {}
                Flow::Call(t) => {
                    f.calls.insert(t);
                }
                Flow::Branch(t) => go(&mut f, t),
                Flow::Jump(t) => {
                    go(&mut f, t);
                    break;
                }
                Flow::JumpIndirect => {
                    let t = tables
                        .get(&pc)
                        .cloned()
                        .or_else(|| inline_table(rom, &f.insns, pc, limit));
                    match t {
                        Some(t) => {
                            for &x in &t.targets {
                                go(&mut f, x);
                            }
                            if t.relative {
                                f.end = f.end.max(t.end());
                            }
                            f.tables.push(t);
                        }
                        None => f.indirect_jumps.push(pc),
                    }
                    break;
                }
                Flow::Return | Flow::Rfi => break,
            }
            pc += 4;
        }
    }
    f
}
