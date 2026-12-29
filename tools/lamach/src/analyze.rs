//! Register liveness, constant addresses, reference evidence and classification.

use crate::layout::{Corpus, Layout};
use crate::ppc::{CTR, Flow, Insn, LR, Regs, XER};
use crate::rom::{
    BOOT_END, COMPILED_START, CROM_BASE, DATA_END, DATA_START, RODATA_END, Rom, TEXT_END,
};
use crate::walk::Func;
use std::collections::{BTreeMap, BTreeSet};

/// Registers that a function reads before it writes them, with the first reader of each.
pub fn live_in(f: &Func, entry: u32) -> Regs {
    let mut input: BTreeMap<u32, Regs> = BTreeMap::new();
    loop {
        let mut changed = false;
        for (&a, i) in f.insns.iter().rev() {
            let mut out = Regs::default();
            for s in f.successors(i) {
                out = out.union(input.get(&s).copied().unwrap_or_default());
            }
            let (u, w) = i.effect();
            let v = u.union(out.minus(w));
            if input.get(&a) != Some(&v) {
                input.insert(a, v);
                changed = true;
            }
        }
        if !changed {
            return input.get(&entry).copied().unwrap_or_default();
        }
    }
}

/// Callee-saved registers whose first use is a store to the stack frame.
fn saved(f: &Func) -> Regs {
    let mut r = Regs::default();
    for i in f.insns.values() {
        if i.ra() == 1 || i.ra() == 11 || i.ra() == 12 {
            match i.name() {
                "stw" | "stmw" => r.gpr |= i.effect().0.gpr & !0x1802,
                "stfd" => r.fpr |= 1 << i.rd(),
                _ => {}
            }
        }
        if i.name() == "mfcr" {
            r.misc |= 0xFF;
        }
    }
    r
}

/// Registers read at entry that the SVR4 calling convention does not supply.
pub fn abi_violation(f: &Func) -> Regs {
    let mut v = live_in(f, f.start);
    let s = saved(f);
    v.gpr &= !(0x7FA | s.gpr);
    v.fpr &= !(0x1FE | s.fpr);
    v.misc &= !(LR | s.misc);
    // A variadic function tests CR bit 6 to see whether the caller passed floating-point arguments.
    v.misc &= !2;
    v
}

pub fn describe(r: Regs) -> String {
    let mut out: Vec<String> = Vec::new();
    (0..32)
        .filter(|n| r.gpr >> n & 1 != 0)
        .for_each(|n| out.push(format!("r{n}")));
    (0..32)
        .filter(|n| r.fpr >> n & 1 != 0)
        .for_each(|n| out.push(format!("f{n}")));
    (0..8)
        .filter(|n| r.misc >> n & 1 != 0)
        .for_each(|n| out.push(format!("cr{n}")));
    for (b, n) in [(LR, "lr"), (CTR, "ctr"), (XER, "xer")] {
        if r.misc & b != 0 {
            out.push(n.into());
        }
    }
    out.join(",")
}

/// A `lis` and the instructions that complete it into an address.
#[derive(Default, Clone)]
pub struct Addresses {
    /// Address of the low-half instruction, with the full value.
    pub low: BTreeMap<u32, u32>,
    /// Address of the `lis`, with one of the full values built from it.
    pub high: BTreeMap<u32, u32>,
}

pub fn is_memory(a: u32) -> bool {
    a < 0x0080_0000 || (CROM_BASE..BOOT_END).contains(&a)
}

type State = [Option<BTreeSet<u32>>; 32];

/// Finds `lis` and low-half pairs with a forward dataflow over the function.
pub fn addresses(f: &Func) -> Addresses {
    let mut states: BTreeMap<u32, State> = BTreeMap::new();
    let mut work: Vec<u32> = vec![f.start];
    states.insert(f.start, Default::default());
    while let Some(a) = work.pop() {
        let Some(i) = f.insns.get(&a) else { continue };
        let mut st = states[&a].clone();
        step(i, &mut st);
        for s in f.successors(i) {
            match states.get_mut(&s) {
                None => {
                    states.insert(s, st.clone());
                    work.push(s);
                }
                Some(old) => {
                    let mut changed = false;
                    for (o, n) in old.iter_mut().zip(&st) {
                        let joined = match (&*o, n) {
                            (Some(x), Some(y)) => Some(x.union(y).copied().collect()),
                            _ => None,
                        };
                        if joined != *o {
                            *o = joined;
                            changed = true;
                        }
                    }
                    if changed {
                        work.push(s);
                    }
                }
            }
        }
    }
    let mut out = Addresses::default();
    for (a, i) in &f.insns {
        if !i.has_low16() || i.ra() == 0 {
            continue;
        }
        let Some(Some(defs)) = states.get(a).map(|s| s[i.ra() as usize].clone()) else {
            continue;
        };
        let his: BTreeSet<u32> = defs.iter().map(|d| f.insns[d].ui()).collect();
        if his.len() != 1 {
            continue;
        }
        let v = (his.first().unwrap() << 16).wrapping_add_signed(i.si());
        if is_memory(v) {
            out.low.insert(*a, v);
            for d in defs {
                out.high.entry(d).or_insert(v);
            }
        }
    }
    out
}

fn step(i: &Insn, st: &mut State) {
    let (_, w) = i.effect();
    for (n, s) in st.iter_mut().enumerate() {
        if w.gpr >> n & 1 != 0 {
            *s = None;
        }
    }
    if i.name() == "addis" && i.ra() == 0 {
        st[i.rd() as usize] = Some(BTreeSet::from([i.addr]));
    }
}

#[derive(Default, Clone)]
pub struct Evidence {
    pub callers: BTreeSet<u32>,
    pub jumps: BTreeSet<u32>,
    pub data: BTreeSet<u32>,
    pub code: BTreeSet<u32>,
}

/// Every reference to a code address, by target.
pub fn references(
    rom: &Rom,
    layout: &Layout,
    c: &Corpus,
    addrs: &BTreeMap<u32, Addresses>,
    compiled: &dyn Fn(u32) -> bool,
) -> BTreeMap<u32, Evidence> {
    let mut out: BTreeMap<u32, Evidence> = BTreeMap::new();
    for f in c.funcs.values() {
        for i in f.insns.values() {
            if let Some(t) = i.target() {
                let own = (f.start..f.end).contains(&t) && t != f.start;
                match i.flow() {
                    crate::ppc::Flow::Call(_) => {
                        out.entry(t).or_default().callers.insert(i.addr);
                    }
                    _ if !own => {
                        out.entry(t).or_default().jumps.insert(i.addr);
                    }
                    _ => {}
                }
            }
        }
        for (&a, &v) in &addrs[&f.start].low {
            if f.insns[&a].name() == "addi"
                && c.owner(v).is_some()
                && !f.tables.iter().any(|t| t.addr == v)
                && (compiled(f.start) || c.funcs.contains_key(&v) && v >= COMPILED_START)
            {
                out.entry(v).or_default().code.insert(a);
            }
        }
    }
    let data = layout
        .ranges
        .iter()
        .filter(|r| matches!(r.kind.as_str(), "data" | "pointers"))
        .map(|r| (r.start, r.end));
    for (a, b) in data.chain([(TEXT_END, RODATA_END), (DATA_START, DATA_END)]) {
        for at in (a..b).step_by(4) {
            let v = rom.word(at).unwrap();
            if v & 3 == 0 && c.funcs.contains_key(&v) && (COMPILED_START..TEXT_END).contains(&v) {
                out.entry(v).or_default().data.insert(at);
            }
        }
    }
    out
}

/// Marks of handwritten assembly: things that GCC 2.7.2 does not generate for this target.
pub fn handwritten(f: &Func) -> Vec<&'static str> {
    let mut why = BTreeSet::new();
    let v = abi_violation(f);
    if v != Regs::default() {
        why.insert("reads a register the caller does not supply");
    }
    for i in f.insns.values() {
        let (u, w) = i.effect();
        if (u.gpr | w.gpr) & 0x2004 != 0 && !matches!(i.name(), "bl" | "bclrl") {
            why.insert("uses r2 or r13");
        }
        match i.name() {
            "mfspr" if i.spr() == 8 && i.rd() != 0 => {
                why.insert("link register kept outside r0");
            }
            "addis" if i.rd() == 0 && i.ra() == 0 && i.ui() == 0 => {
                why.insert("lis r0,0 for zero");
            }
            "rfi" | "mtmsr" | "mtsrin" | "tlbie" | "tlbsync" | "tlbld" | "tlbli" | "dcbf"
            | "icbi" | "ba" => {
                why.insert("supervisor or cache instruction");
            }
            "stmw" | "lmw" => {
                why.insert("load or store multiple");
            }
            "bcl" => {
                why.insert("conditional call");
            }
            _ => {}
        }
        if i.overflow() {
            why.insert("overflow form of an add or subtract");
        }
        if i.name() == "stwu" && i.ra() == 1 && i.si() & 15 != 0 {
            why.insert("frame is not 16-byte aligned");
        }
        if i.name() == "addi" && i.rd() == 1 && i.ra() == 1 && i.si() < 0 {
            why.insert("frame without a back chain");
        }
    }
    let compares: Vec<u32> = f
        .insns
        .values()
        .filter(|i| i.name().starts_with("cmp"))
        .map(|i| i.crd())
        .collect();
    if !compares.is_empty() && compares.iter().all(|&n| n == 0) {
        why.insert("compares into cr0 first");
    }
    if !f.tails.is_empty() {
        why.insert("jumps into another function");
    }
    why.into_iter().collect()
}

/// Data words that name an address right after the end of a path, but not a known entry.
pub fn missed_pointers(rom: &Rom, c: &Corpus, listed: &BTreeMap<u32, u32>) -> Vec<String> {
    let mut out = Vec::new();
    for at in (TEXT_END..RODATA_END)
        .chain(DATA_START..DATA_END)
        .step_by(4)
    {
        let v = rom.word(at).unwrap();
        let Some(f) = c
            .owner(v)
            .filter(|_| v & 3 == 0 && (COMPILED_START..TEXT_END).contains(&v))
        else {
            continue;
        };
        if v == f.start || listed.contains_key(&v) {
            continue;
        }
        let neighbors = [at.wrapping_sub(4), at + 4]
            .iter()
            .filter(|a| {
                rom.word(**a)
                    .is_some_and(|n| n >= COMPILED_START && c.funcs.contains_key(&n))
            })
            .count();
        let after_end = f.insns.get(&(v - 4)).is_none_or(|i| {
            use Flow::{Jump, JumpIndirect, Return, Rfi};
            matches!(i.flow(), Return | Rfi | Jump(_) | JumpIndirect)
        });
        if neighbors == 2 || (neighbors == 1 && after_end) {
            out.push(format!("{at:08X} holds {v:08X}, inside {:08X}", f.start));
        }
    }
    out
}

/// Paths that return with the stack pointer moved, or that reach one address with two depths.
pub fn stack_problems(f: &Func) -> Vec<String> {
    let mut depth: BTreeMap<u32, i32> = BTreeMap::from([(f.start, 0)]);
    let mut work = vec![f.start];
    let mut out = Vec::new();
    while let Some(a) = work.pop() {
        let Some(i) = f.insns.get(&a) else { continue };
        let mut d = depth[&a];
        if matches!(
            i.flow(),
            crate::ppc::Flow::Return | crate::ppc::Flow::ReturnIf
        ) && d != 0
        {
            out.push(format!(
                "{:08X} returns at {a:08X} with the stack moved by {d}",
                f.start
            ));
        }
        if matches!(i.name(), "stwu" | "addi") && i.ra() == 1 && (i.name() == "stwu" || i.rd() == 1)
        {
            d += i.si();
        }
        for s in f.successors(i) {
            match depth.insert(s, d) {
                None => work.push(s),
                Some(old) if old != d => {
                    out.push(format!("{s:08X} is reached with stack {old} and {d}"))
                }
                Some(_) => {}
            }
        }
    }
    out
}
