//! PowerPC 603e instruction table, field access, register effects and text form.

use std::fmt::Write;

pub struct Form {
    pub name: &'static str,
    mask: u32,
    value: u32,
    pub ops: &'static str,
    oe: bool,
    rc: bool,
}

const fn d(op: u32, name: &'static str, ops: &'static str) -> Form {
    Form {
        name,
        mask: 0xFC00_0000,
        value: op << 26,
        ops,
        oe: false,
        rc: false,
    }
}
const fn m(name: &'static str, mask: u32, value: u32, ops: &'static str) -> Form {
    Form {
        name,
        mask,
        value,
        ops,
        oe: false,
        rc: false,
    }
}
/// X form with a full ten-bit extended opcode. `zero` holds the reserved fields that must be clear.
const fn x(xo: u32, name: &'static str, ops: &'static str, zero: u32) -> Form {
    Form {
        name,
        mask: 0xFC00_07FF | zero,
        value: (31 << 26) | (xo << 1),
        ops,
        oe: false,
        rc: false,
    }
}
const fn xr(xo: u32, name: &'static str, ops: &'static str, zero: u32) -> Form {
    Form {
        name,
        mask: 0xFC00_07FE | zero,
        value: (31 << 26) | (xo << 1),
        ops,
        oe: false,
        rc: true,
    }
}
const fn xo(xo: u32, name: &'static str, ops: &'static str, zero: u32) -> Form {
    Form {
        name,
        mask: 0xFC00_03FE | zero,
        value: (31 << 26) | (xo << 1),
        ops,
        oe: true,
        rc: true,
    }
}
const fn a(op: u32, xo: u32, name: &'static str, ops: &'static str, zero: u32) -> Form {
    Form {
        name,
        mask: 0xFC00_003E | zero,
        value: (op << 26) | (xo << 1),
        ops,
        oe: false,
        rc: true,
    }
}
const fn fx(xo: u32, name: &'static str, ops: &'static str, zero: u32) -> Form {
    Form {
        name,
        mask: 0xFC00_07FE | zero,
        value: (63 << 26) | (xo << 1),
        ops,
        oe: false,
        rc: true,
    }
}
const fn cr(xo: u32, name: &'static str) -> Form {
    Form {
        name,
        mask: 0xFC00_07FF,
        value: (19 << 26) | (xo << 1),
        ops: "bD,bA,bB",
        oe: false,
        rc: false,
    }
}

const RD: u32 = 31 << 21;
const RA: u32 = 31 << 16;
const RB: u32 = 31 << 11;
const RC: u32 = 31 << 6;

static FORMS: &[Form] = &[
    d(3, "twi", "TO,rA,si"),
    d(7, "mulli", "rD,rA,si"),
    d(8, "subfic", "rD,rA,si"),
    m("cmplwi", 0xFC60_0000, 10 << 26, "crD,rA,ui"),
    m("cmpwi", 0xFC60_0000, 11 << 26, "crD,rA,si"),
    d(12, "addic", "rD,rA,si"),
    d(13, "addic.", "rD,rA,si"),
    d(14, "addi", "rD,rA0,si"),
    d(15, "addis", "rD,rA0,hi"),
    m("bc", 0xFC00_0003, 16 << 26, "BO,BI,t14"),
    m("bcl", 0xFC00_0003, (16 << 26) | 1, "BO,BI,t14"),
    m("bca", 0xFC00_0003, (16 << 26) | 2, "BO,BI,a14"),
    m("bcla", 0xFC00_0003, (16 << 26) | 3, "BO,BI,a14"),
    m("sc", 0xFFFF_FFFF, 0x4400_0002, ""),
    m("b", 0xFC00_0003, 18 << 26, "t24"),
    m("bl", 0xFC00_0003, (18 << 26) | 1, "t24"),
    m("ba", 0xFC00_0003, (18 << 26) | 2, "a24"),
    m("bla", 0xFC00_0003, (18 << 26) | 3, "a24"),
    m("mcrf", 0xFC63_FFFF, 19 << 26, "crD,crS"),
    m("bclr", 0xFC00_FFFF, 0x4C00_0020, "BO,BI"),
    m("bclrl", 0xFC00_FFFF, 0x4C00_0021, "BO,BI"),
    m("bcctr", 0xFC00_FFFF, 0x4C00_0420, "BO,BI"),
    m("bcctrl", 0xFC00_FFFF, 0x4C00_0421, "BO,BI"),
    m("rfi", 0xFFFF_FFFF, 0x4C00_0064, ""),
    m("isync", 0xFFFF_FFFF, 0x4C00_012C, ""),
    cr(33, "crnor"),
    cr(129, "crandc"),
    cr(193, "crxor"),
    cr(225, "crnand"),
    cr(257, "crand"),
    cr(289, "creqv"),
    cr(417, "crorc"),
    cr(449, "cror"),
    Form {
        name: "rlwimi",
        mask: 0xFC00_0000,
        value: 20 << 26,
        ops: "rA+,rS,SH,MB,ME",
        oe: false,
        rc: true,
    },
    Form {
        name: "rlwinm",
        mask: 0xFC00_0000,
        value: 21 << 26,
        ops: "rA=,rS,SH,MB,ME",
        oe: false,
        rc: true,
    },
    Form {
        name: "rlwnm",
        mask: 0xFC00_0000,
        value: 23 << 26,
        ops: "rA=,rS,rB,MB,ME",
        oe: false,
        rc: true,
    },
    d(24, "ori", "rA=,rS,ui"),
    d(25, "oris", "rA=,rS,ui"),
    d(26, "xori", "rA=,rS,ui"),
    d(27, "xoris", "rA=,rS,ui"),
    d(28, "andi.", "rA=,rS,ui"),
    d(29, "andis.", "rA=,rS,ui"),
    x(0, "cmpw", "crD,rA,rB", 0x0060_0000),
    x(32, "cmplw", "crD,rA,rB", 0x0060_0000),
    m("cmp", 0xFC60_07FF, 0x7C20_0000, "crD,L1,rA,rB"),
    x(4, "tw", "TO,rA,rB", 0),
    xo(8, "subfc", "rD,rA,rB", 0),
    xo(10, "addc", "rD,rA,rB", 0),
    xo(40, "subf", "rD,rA,rB", 0),
    xo(104, "neg", "rD,rA", RB),
    xo(136, "subfe", "rD,rA,rB", 0),
    xo(138, "adde", "rD,rA,rB", 0),
    xo(200, "subfze", "rD,rA", RB),
    xo(202, "addze", "rD,rA", RB),
    xo(232, "subfme", "rD,rA", RB),
    xo(234, "addme", "rD,rA", RB),
    xo(235, "mullw", "rD,rA,rB", 0),
    xo(266, "add", "rD,rA,rB", 0),
    xo(459, "divwu", "rD,rA,rB", 0),
    xo(491, "divw", "rD,rA,rB", 0),
    xr(11, "mulhwu", "rD,rA,rB", 0),
    xr(75, "mulhw", "rD,rA,rB", 0),
    x(19, "mfcr", "rD", RA | RB),
    x(83, "mfmsr", "rD", RA | RB),
    x(144, "mtcrf", "CRM,rS", 0x0010_0800),
    x(146, "mtmsr", "rS", RA | RB),
    x(210, "mtsr", "SR,rS", 0x0010_0000 | RB),
    x(242, "mtsrin", "rS,rB", RA),
    x(595, "mfsr", "rD,SR", 0x0010_0000 | RB),
    x(659, "mfsrin", "rD,rB", RA),
    x(339, "mfspr", "rD,SPR", 0),
    x(467, "mtspr", "SPR,rS", 0),
    x(371, "mftb", "rD,TBR", 0),
    x(512, "mcrxr", "crD", 0x0060_0000 | RA | RB),
    x(20, "lwarx", "rD,rA0,rB", 0),
    m(
        "stwcx.",
        0xFC00_07FF,
        (31 << 26) | (150 << 1) | 1,
        "rS,rA0,rB",
    ),
    x(23, "lwzx", "rD,rA0,rB", 0),
    x(55, "lwzux", "rD,rA+,rB", 0),
    x(87, "lbzx", "rD,rA0,rB", 0),
    x(119, "lbzux", "rD,rA+,rB", 0),
    x(279, "lhzx", "rD,rA0,rB", 0),
    x(311, "lhzux", "rD,rA+,rB", 0),
    x(343, "lhax", "rD,rA0,rB", 0),
    x(375, "lhaux", "rD,rA+,rB", 0),
    x(534, "lwbrx", "rD,rA0,rB", 0),
    x(790, "lhbrx", "rD,rA0,rB", 0),
    x(151, "stwx", "rS,rA0,rB", 0),
    x(183, "stwux", "rS,rA+,rB", 0),
    x(215, "stbx", "rS,rA0,rB", 0),
    x(247, "stbux", "rS,rA+,rB", 0),
    x(407, "sthx", "rS,rA0,rB", 0),
    x(439, "sthux", "rS,rA+,rB", 0),
    x(662, "stwbrx", "rS,rA0,rB", 0),
    x(918, "sthbrx", "rS,rA0,rB", 0),
    x(533, "lswx", "rD,rA0,rB", 0),
    x(597, "lswi", "rD,rA0,NB", 0),
    x(661, "stswx", "rS,rA0,rB", 0),
    x(725, "stswi", "rS,rA0,NB", 0),
    x(535, "lfsx", "fD,rA0,rB", 0),
    x(567, "lfsux", "fD,rA+,rB", 0),
    x(599, "lfdx", "fD,rA0,rB", 0),
    x(631, "lfdux", "fD,rA+,rB", 0),
    x(663, "stfsx", "fS,rA0,rB", 0),
    x(695, "stfsux", "fS,rA+,rB", 0),
    x(727, "stfdx", "fS,rA0,rB", 0),
    x(759, "stfdux", "fS,rA+,rB", 0),
    x(983, "stfiwx", "fS,rA0,rB", 0),
    xr(24, "slw", "rA=,rS,rB", 0),
    xr(536, "srw", "rA=,rS,rB", 0),
    xr(792, "sraw", "rA=,rS,rB", 0),
    xr(824, "srawi", "rA=,rS,SH", 0),
    xr(26, "cntlzw", "rA=,rS", RB),
    xr(922, "extsh", "rA=,rS", RB),
    xr(954, "extsb", "rA=,rS", RB),
    xr(28, "and", "rA=,rS,rB", 0),
    xr(60, "andc", "rA=,rS,rB", 0),
    xr(124, "nor", "rA=,rS,rB", 0),
    xr(284, "eqv", "rA=,rS,rB", 0),
    xr(316, "xor", "rA=,rS,rB", 0),
    xr(412, "orc", "rA=,rS,rB", 0),
    xr(444, "or", "rA=,rS,rB", 0),
    xr(476, "nand", "rA=,rS,rB", 0),
    x(54, "dcbst", "rA0,rB", RD),
    x(86, "dcbf", "rA0,rB", RD),
    x(246, "dcbtst", "rA0,rB", RD),
    x(278, "dcbt", "rA0,rB", RD),
    x(470, "dcbi", "rA0,rB", RD),
    x(982, "icbi", "rA0,rB", RD),
    x(1014, "dcbz", "rA0,rB", RD),
    x(306, "tlbie", "rB", RD | RA),
    x(566, "tlbsync", "", RD | RA | RB),
    x(978, "tlbld", "rB", RD | RA),
    x(1010, "tlbli", "rB", RD | RA),
    x(598, "sync", "", RD | RA | RB),
    x(854, "eieio", "", RD | RA | RB),
    x(310, "eciwx", "rD,rA0,rB", 0),
    x(438, "ecowx", "rS,rA0,rB", 0),
    d(32, "lwz", "rD,d(rA0)"),
    d(33, "lwzu", "rD,d(rA+)"),
    d(34, "lbz", "rD,d(rA0)"),
    d(35, "lbzu", "rD,d(rA+)"),
    d(36, "stw", "rS,d(rA0)"),
    d(37, "stwu", "rS,d(rA+)"),
    d(38, "stb", "rS,d(rA0)"),
    d(39, "stbu", "rS,d(rA+)"),
    d(40, "lhz", "rD,d(rA0)"),
    d(41, "lhzu", "rD,d(rA+)"),
    d(42, "lha", "rD,d(rA0)"),
    d(43, "lhau", "rD,d(rA+)"),
    d(44, "sth", "rS,d(rA0)"),
    d(45, "sthu", "rS,d(rA+)"),
    d(46, "lmw", "rD,d(rA0)"),
    d(47, "stmw", "rS,d(rA0)"),
    d(48, "lfs", "fD,d(rA0)"),
    d(49, "lfsu", "fD,d(rA+)"),
    d(50, "lfd", "fD,d(rA0)"),
    d(51, "lfdu", "fD,d(rA+)"),
    d(52, "stfs", "fS,d(rA0)"),
    d(53, "stfsu", "fS,d(rA+)"),
    d(54, "stfd", "fS,d(rA0)"),
    d(55, "stfdu", "fS,d(rA+)"),
    a(59, 18, "fdivs", "fD,fA,fB", RC),
    a(59, 20, "fsubs", "fD,fA,fB", RC),
    a(59, 21, "fadds", "fD,fA,fB", RC),
    a(59, 24, "fres", "fD,fB", RA | RC),
    a(59, 25, "fmuls", "fD,fA,fC", RB),
    a(59, 28, "fmsubs", "fD,fA,fC,fB", 0),
    a(59, 29, "fmadds", "fD,fA,fC,fB", 0),
    a(59, 30, "fnmsubs", "fD,fA,fC,fB", 0),
    a(59, 31, "fnmadds", "fD,fA,fC,fB", 0),
    a(63, 18, "fdiv", "fD,fA,fB", RC),
    a(63, 20, "fsub", "fD,fA,fB", RC),
    a(63, 21, "fadd", "fD,fA,fB", RC),
    a(63, 23, "fsel", "fD,fA,fC,fB", 0),
    a(63, 25, "fmul", "fD,fA,fC", RB),
    a(63, 26, "frsqrte", "fD,fB", RA | RC),
    a(63, 28, "fmsub", "fD,fA,fC,fB", 0),
    a(63, 29, "fmadd", "fD,fA,fC,fB", 0),
    a(63, 30, "fnmsub", "fD,fA,fC,fB", 0),
    a(63, 31, "fnmadd", "fD,fA,fC,fB", 0),
    m("fcmpu", 0xFC60_07FF, 63 << 26, "crD,fA,fB"),
    m("fcmpo", 0xFC60_07FF, (63 << 26) | (32 << 1), "crD,fA,fB"),
    m("mcrfs", 0xFC63_FFFF, (63 << 26) | (64 << 1), "crD,crS"),
    fx(12, "frsp", "fD,fB", RA),
    fx(14, "fctiw", "fD,fB", RA),
    fx(15, "fctiwz", "fD,fB", RA),
    fx(40, "fneg", "fD,fB", RA),
    fx(72, "fmr", "fD,fB", RA),
    fx(136, "fnabs", "fD,fB", RA),
    fx(264, "fabs", "fD,fB", RA),
    fx(583, "mffs", "fD", RA | RB),
    fx(38, "mtfsb1", "bD", RA | RB),
    fx(70, "mtfsb0", "bD", RA | RB),
    fx(134, "mtfsfi", "crD,IMM", 0x007F_0800),
    fx(711, "mtfsf", "FM,fB", 0x0201_0000),
];

#[derive(Clone, Copy, PartialEq, Eq, Debug)]
pub enum Flow {
    Next,
    Call(u32),
    CallIndirect,
    Jump(u32),
    Branch(u32),
    Return,
    ReturnIf,
    JumpIndirect,
    Rfi,
}

#[derive(Clone, Copy, Default, PartialEq, Eq, Debug)]
pub struct Regs {
    pub gpr: u32,
    pub fpr: u32,
    /// Bits 0-7 are the condition fields, then LR, CTR and XER.
    pub misc: u32,
}

pub const LR: u32 = 1 << 8;
pub const CTR: u32 = 1 << 9;
pub const XER: u32 = 1 << 10;

impl Regs {
    pub fn union(self, o: Regs) -> Regs {
        Regs {
            gpr: self.gpr | o.gpr,
            fpr: self.fpr | o.fpr,
            misc: self.misc | o.misc,
        }
    }
    pub fn minus(self, o: Regs) -> Regs {
        Regs {
            gpr: self.gpr & !o.gpr,
            fpr: self.fpr & !o.fpr,
            misc: self.misc & !o.misc,
        }
    }
}

#[derive(Clone, Copy)]
pub struct Insn {
    pub addr: u32,
    pub word: u32,
    pub form: &'static Form,
}

pub fn decode(addr: u32, word: u32) -> Option<Insn> {
    let form = FORMS.iter().find(|f| word & f.mask == f.value)?;
    let i = Insn { addr, word, form };
    if form.ops.contains("rA+") && form.name != "rlwimi" {
        let load = form.ops.starts_with("rD");
        if i.ra() == 0 || (load && i.ra() == i.rd()) {
            return None;
        }
    }
    if form.name.starts_with("bc")
        && !matches!(i.bo() & 0b11110, 0 | 2 | 4 | 8 | 10 | 12 | 16 | 18 | 20)
    {
        return None;
    }
    if form.name.starts_with("bcctr") && i.bo() & 4 == 0 {
        return None;
    }
    if matches!(form.name, "mfspr" | "mtspr") && spr_name(i.spr()).is_none() {
        return None;
    }
    Some(i)
}

pub fn spr_name(n: u32) -> Option<&'static str> {
    Some(match n {
        1 => "xer",
        8 => "lr",
        9 => "ctr",
        18 => "dsisr",
        19 => "dar",
        22 => "dec",
        25 => "sdr1",
        26 => "srr0",
        27 => "srr1",
        272 => "sprg0",
        273 => "sprg1",
        274 => "sprg2",
        275 => "sprg3",
        282 => "ear",
        284 => "tbl",
        285 => "tbu",
        287 => "pvr",
        528 => "ibat0u",
        529 => "ibat0l",
        530 => "ibat1u",
        531 => "ibat1l",
        532 => "ibat2u",
        533 => "ibat2l",
        534 => "ibat3u",
        535 => "ibat3l",
        536 => "dbat0u",
        537 => "dbat0l",
        538 => "dbat1u",
        539 => "dbat1l",
        540 => "dbat2u",
        541 => "dbat2l",
        542 => "dbat3u",
        543 => "dbat3l",
        976 => "dmiss",
        977 => "dcmp",
        978 => "hash1",
        979 => "hash2",
        980 => "imiss",
        981 => "icmp",
        982 => "rpa",
        1008 => "hid0",
        1009 => "hid1",
        1010 => "iabr",
        _ => return None,
    })
}

const CONDS: [[&str; 4]; 2] = [["ge", "le", "ne", "ns"], ["lt", "gt", "eq", "so"]];

impl Insn {
    pub fn name(&self) -> &'static str {
        self.form.name
    }
    pub fn rd(&self) -> u32 {
        (self.word >> 21) & 31
    }
    pub fn ra(&self) -> u32 {
        (self.word >> 16) & 31
    }
    pub fn rb(&self) -> u32 {
        (self.word >> 11) & 31
    }
    pub fn rc(&self) -> u32 {
        (self.word >> 6) & 31
    }
    pub fn si(&self) -> i32 {
        i32::from(self.word as u16 as i16)
    }
    pub fn ui(&self) -> u32 {
        self.word & 0xFFFF
    }
    pub fn bo(&self) -> u32 {
        self.rd()
    }
    pub fn bi(&self) -> u32 {
        self.ra()
    }
    pub fn crd(&self) -> u32 {
        (self.word >> 23) & 7
    }
    pub fn crs(&self) -> u32 {
        (self.word >> 18) & 7
    }
    pub fn mb(&self) -> u32 {
        (self.word >> 6) & 31
    }
    pub fn me(&self) -> u32 {
        (self.word >> 1) & 31
    }
    pub fn spr(&self) -> u32 {
        ((self.word >> 16) & 31) | ((self.word >> 6) & 0x3E0)
    }
    pub fn record(&self) -> bool {
        self.form.rc && self.word & 1 != 0
    }
    pub fn overflow(&self) -> bool {
        self.form.oe && self.word & 0x400 != 0
    }
    /// A `d(rA)` operand, or the immediate of `addi`.
    pub fn has_low16(&self) -> bool {
        self.form.ops.contains("d(") || self.name() == "addi"
    }

    pub fn target(&self) -> Option<u32> {
        let w = self.word;
        let d14 = ((w & 0xFFFC) as u16 as i16) as i32 as u32;
        let d24 = (((w & 0x03FF_FFFC) << 6) as i32 >> 6) as u32;
        Some(match self.name() {
            "bc" | "bcl" => self.addr.wrapping_add(d14),
            "bca" | "bcla" => d14,
            "b" | "bl" => self.addr.wrapping_add(d24),
            "ba" | "bla" => d24,
            _ => return None,
        })
    }

    pub fn flow(&self) -> Flow {
        let always = self.bo() & 0b10100 == 0b10100;
        match self.name() {
            "b" | "ba" => Flow::Jump(self.target().unwrap()),
            "bl" | "bla" | "bcl" | "bcla" => Flow::Call(self.target().unwrap()),
            "bc" | "bca" if always => Flow::Jump(self.target().unwrap()),
            "bc" | "bca" => Flow::Branch(self.target().unwrap()),
            "bclr" if always => Flow::Return,
            "bclr" => Flow::ReturnIf,
            "bcctr" => Flow::JumpIndirect,
            "bclrl" | "bcctrl" => Flow::CallIndirect,
            "rfi" => Flow::Rfi,
            _ => Flow::Next,
        }
    }

    /// Registers read and written. A call writes every volatile register.
    pub fn effect(&self) -> (Regs, Regs) {
        let (mut u, mut w) = (Regs::default(), Regs::default());
        let g = |n: u32| 1u32 << n;
        for op in self.form.ops.split(',') {
            match op {
                "rD" if self.name() == "lmw" => w.gpr |= !0 << self.rd(),
                "rS" if self.name() == "stmw" => u.gpr |= !0 << self.rd(),
                "rD" => w.gpr |= g(self.rd()),
                "rS" => u.gpr |= g(self.rd()),
                "rA" => u.gpr |= g(self.ra()),
                "rA0" | "d(rA0)" if self.ra() != 0 => u.gpr |= g(self.ra()),
                "rA=" => w.gpr |= g(self.ra()),
                "rA+" | "d(rA+)" => {
                    u.gpr |= g(self.ra());
                    w.gpr |= g(self.ra());
                }
                "rB" => u.gpr |= g(self.rb()),
                "fD" => w.fpr |= g(self.rd()),
                "fS" => u.fpr |= g(self.rd()),
                "fA" => u.fpr |= g(self.ra()),
                "fB" => u.fpr |= g(self.rb()),
                "fC" => u.fpr |= g(self.rc()),
                "crD" if !self.name().starts_with("mtfs") => w.misc |= g(self.crd()),
                "crS" if self.name() == "mcrf" => u.misc |= g(self.crs()),
                "bD" if self.word >> 26 == 19 => {
                    let same = self.ra() == self.rb() && matches!(self.name(), "crxor" | "creqv");
                    if !same {
                        u.misc |= g(self.ra() / 4) | g(self.rb() / 4) | g(self.rd() / 4);
                    }
                    w.misc |= g(self.rd() / 4);
                }
                "CRM" => (0..8)
                    .filter(|k| self.word & (0x8_0000 >> k) != 0)
                    .for_each(|k| w.misc |= g(k)),
                "BO" => {
                    if self.bo() & 0b10000 == 0 {
                        u.misc |= g(self.bi() / 4);
                    }
                    if self.bo() & 0b00100 == 0 {
                        u.misc |= CTR;
                        w.misc |= CTR;
                    }
                }
                "SPR" => {
                    let bit = match self.spr() {
                        8 => LR,
                        9 => CTR,
                        1 => XER,
                        _ => 0,
                    };
                    if self.name() == "mfspr" {
                        u.misc |= bit
                    } else {
                        w.misc |= bit
                    }
                }
                _ => {}
            }
        }
        match self.name() {
            "or" | "xor" | "nor" | "and" if self.rd() == self.rb() && self.name() == "xor" => {
                u.gpr = 0
            }
            "subf" | "subfe" if self.ra() == self.rb() => u.gpr = 0,
            _ => {}
        }
        match self.name() {
            "subfe" | "adde" | "subfze" | "addze" | "subfme" | "addme" => {
                u.misc |= XER;
                w.misc |= XER;
            }
            "subfic" | "addic" | "addic." | "subfc" | "addc" | "sraw" | "srawi" => w.misc |= XER,
            "bclr" => u.misc |= LR,
            "bclrl" => {
                u.misc |= LR;
                w.misc |= LR;
            }
            "bcctr" | "bcctrl" => u.misc |= CTR,
            "mfcr" => u.misc |= 0xFF,
            _ => {}
        }
        if self.record() {
            w.misc |= if self.word >> 26 >= 59 { 2 } else { 1 };
        }
        if matches!(self.name(), "addic." | "andi." | "andis." | "stwcx.") {
            w.misc |= 1;
        }
        if matches!(self.flow(), Flow::Call(_) | Flow::CallIndirect) {
            w.gpr |= 0x1FF9;
            w.fpr |= 0x3FFF;
            w.misc |= 0b1110_0011 | LR | CTR | XER;
        }
        (u, w)
    }

    fn cond_suffix(&self) -> Option<(&'static str, u32)> {
        match self.bo() {
            4 | 12 => Some((
                CONDS[(self.bo() >> 3) as usize & 1][self.bi() as usize & 3],
                self.bi() / 4,
            )),
            _ => None,
        }
    }

    /// Text in GNU syntax. `label` names a branch target, `low` gives a symbol for a 16-bit field.
    pub fn text(&self, label: &dyn Fn(u32) -> String, low: Option<&str>) -> String {
        let r = |n: u32| format!("r{n}");
        let crp = |c: u32| {
            if c == 0 {
                String::new()
            } else {
                format!("cr{c}, ")
            }
        };
        let imm = low.map_or_else(|| self.si().to_string(), str::to_string);
        let simple = match self.name() {
            "addi" if self.ra() == 0 => Some(format!("li r{}, {imm}", self.rd())),
            "addis" => {
                let hi = low.map_or_else(|| format!("{:#x}", self.ui()), str::to_string);
                Some(if self.ra() == 0 {
                    format!("lis r{}, {hi}", self.rd())
                } else {
                    format!(
                        "addis r{}, r{}, {}",
                        self.rd(),
                        self.ra(),
                        low.map_or(self.si().to_string(), str::to_string)
                    )
                })
            }
            "ori" if self.word == 0x6000_0000 => Some("nop".into()),
            "or" if self.rd() == self.rb() => Some(format!(
                "mr{} r{}, r{}",
                if self.record() { "." } else { "" },
                self.ra(),
                self.rd()
            )),
            "mfspr" if matches!(self.spr(), 8 | 9) => Some(format!(
                "mf{} r{}",
                spr_name(self.spr()).unwrap(),
                self.rd()
            )),
            "mtspr" if matches!(self.spr(), 8 | 9) => Some(format!(
                "mt{} r{}",
                spr_name(self.spr()).unwrap(),
                self.rd()
            )),
            "rlwinm" => {
                let dot = if self.record() { "." } else { "" };
                let (sh, mb, me) = (self.rb(), self.mb(), self.me());
                let (ra, rs) = (r(self.ra()), r(self.rd()));
                if sh != 0 && mb == 0 && me == 31 - sh {
                    Some(format!("slwi{dot} {ra}, {rs}, {sh}"))
                } else if sh != 0 && me == 31 && mb == 32 - sh {
                    Some(format!("srwi{dot} {ra}, {rs}, {mb}"))
                } else if sh == 0 && me == 31 && mb != 0 {
                    Some(format!("clrlwi{dot} {ra}, {rs}, {mb}"))
                } else {
                    None
                }
            }
            "crxor" if self.rd() == self.ra() && self.ra() == self.rb() => {
                Some(format!("crclr {}", self.rd()))
            }
            "creqv" if self.rd() == self.ra() && self.ra() == self.rb() => {
                Some(format!("crset {}", self.rd()))
            }
            "bclr" if self.word == 0x4E80_0020 => Some("blr".into()),
            "bclrl" if self.word == 0x4E80_0021 => Some("blrl".into()),
            "bcctr" if self.word == 0x4E80_0420 => Some("bctr".into()),
            "bcctrl" if self.word == 0x4E80_0421 => Some("bctrl".into()),
            "bc" => match self.bo() {
                16 if self.bi() == 0 => Some(format!("bdnz {}", label(self.target().unwrap()))),
                18 if self.bi() == 0 => Some(format!("bdz {}", label(self.target().unwrap()))),
                _ => self
                    .cond_suffix()
                    .map(|(c, f)| format!("b{c} {}{}", crp(f), label(self.target().unwrap()))),
            },
            "bclr" => self.cond_suffix().map(|(c, f)| {
                format!(
                    "b{c}lr{}",
                    if f == 0 {
                        String::new()
                    } else {
                        format!(" cr{f}")
                    }
                )
            }),
            "cmpwi" | "cmplwi" => Some(format!(
                "{} {}r{}, {}",
                self.name(),
                crp(self.crd()),
                self.ra(),
                if self.name() == "cmpwi" {
                    self.si().to_string()
                } else {
                    self.ui().to_string()
                }
            )),
            "cmpw" | "cmplw" => Some(format!(
                "{} {}r{}, r{}",
                self.name(),
                crp(self.crd()),
                self.ra(),
                self.rb()
            )),
            _ => None,
        };
        if let Some(s) = simple {
            return s;
        }
        let mut out = String::from(self.name());
        if self.overflow() {
            out.push('o')
        }
        if self.record() {
            out.push('.')
        }
        for (k, op) in self
            .form
            .ops
            .split(',')
            .filter(|o| !o.is_empty())
            .enumerate()
        {
            out.push_str(if k == 0 { " " } else { ", " });
            let _ = match op {
                "rD" | "rS" => write!(out, "r{}", self.rd()),
                "rA" | "rA=" | "rA+" => write!(out, "r{}", self.ra()),
                "rA0" if self.ra() == 0 => write!(out, "0"),
                "rA0" => write!(out, "r{}", self.ra()),
                "rB" => write!(out, "r{}", self.rb()),
                "d(rA0)" if self.ra() == 0 => write!(out, "{imm}(0)"),
                "d(rA0)" | "d(rA+)" => write!(out, "{imm}(r{})", self.ra()),
                "fD" | "fS" => write!(out, "f{}", self.rd()),
                "fA" => write!(out, "f{}", self.ra()),
                "fB" => write!(out, "f{}", self.rb()),
                "fC" => write!(out, "f{}", self.rc()),
                "crD" => write!(out, "cr{}", self.crd()),
                "crS" => write!(out, "cr{}", self.crs()),
                "bD" | "BO" | "TO" => write!(out, "{}", self.rd()),
                "bA" | "BI" => write!(out, "{}", self.ra()),
                "bB" | "SH" | "NB" => write!(out, "{}", self.rb()),
                "MB" => write!(out, "{}", self.mb()),
                "ME" => write!(out, "{}", self.me()),
                "si" => out.write_str(&imm),
                "ui" => write!(out, "{:#x}", self.ui()),
                "SPR" | "TBR" => write!(out, "{}", self.spr()),
                "SR" => write!(out, "{}", self.ra() & 15),
                "CRM" => write!(out, "{:#x}", (self.word >> 12) & 0xFF),
                "FM" => write!(out, "{:#x}", (self.word >> 17) & 0xFF),
                "IMM" => write!(out, "{}", (self.word >> 12) & 15),
                "L1" => out.write_str("1"),
                "t14" | "t24" => out.write_str(&label(self.target().unwrap())),
                "a14" | "a24" => write!(out, "{:#x}", self.target().unwrap()),
                other => unreachable!("operand {other}"),
            };
        }
        out
    }
}
