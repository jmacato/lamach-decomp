//! Large tables of numbers: `config/assets.tsv` names them, and the build writes them as C from the ROM.

use crate::layout::{hex, tsv};
use crate::rom::Rom;
use std::fmt::Write;
use std::fs;
use std::path::Path;

pub const LIST: &str = "config/assets.tsv";
pub const DIR: &str = "build/assets";

/// The shortest text that gives the same number.
pub fn float(text: String) -> String {
    let v: f64 = text.parse().unwrap();
    let digits = text.trim_matches(['-', '.']).len();
    if v != 0.0 && digits > 16 && !(1e-4..1e9).contains(&v.abs()) {
        return format!("{v:e}");
    }
    if text.contains('.') {
        text
    } else {
        text + ".0"
    }
}

fn number(bytes: &[u8], code: &str) -> String {
    let v = bytes.iter().fold(0u64, |v, &b| v << 8 | b as u64);
    let shift = 64 - 8 * bytes.len();
    match &code[..1] {
        "f" if bytes.len() == 4 => float(f32::from_bits(v as u32).to_string()) + "f",
        "f" => float(f64::from_bits(v).to_string()),
        "s" => (((v << shift) as i64) >> shift).to_string(),
        "x" => format!("0x{v:0w$X}", w = 2 * bytes.len()),
        _ => v.to_string(),
    }
}

fn size(code: &str) -> usize {
    code[1..].parse::<usize>().unwrap() / 8
}

/// The numbers of a range. `codes` are the types of the numbers of one row: `u8`, `s16`, `x32`, `f32`.
fn table(rom: &Rom, from: u32, to: u32, codes: &str) -> Result<String, String> {
    let codes: Vec<&str> = codes.split(' ').collect();
    let row: usize = codes.iter().map(|c| size(c)).sum();
    let o = Rom::offset(from).ok_or("not in the ROM")?;
    let bytes = &rom.crom[o..o + (to - from) as usize];
    if !bytes.len().is_multiple_of(row) {
        return Err(format!(
            "{from:08X}: {} bytes are not rows of {row}",
            bytes.len()
        ));
    }
    let mut out = String::new();
    let mut line = String::new();
    for part in bytes.chunks(row) {
        let mut at = 0;
        let mut text = Vec::new();
        for c in &codes {
            text.push(number(&part[at..at + size(c)], c));
            at += size(c);
        }
        let text = text.join(", ") + ",";
        if codes.len() > 1 || line.len() + text.len() > 98 {
            if !line.is_empty() {
                let _ = writeln!(out, "{line}");
            }
            line.clear();
        }
        if !line.is_empty() {
            line.push(' ');
        }
        line += &text;
    }
    let _ = writeln!(out, "{line}");
    Ok(out)
}

/// Bytes in all tables of the list.
pub fn total(root: &Path) -> u32 {
    let rows = tsv(&root.join(LIST));
    rows.iter().map(|r| hex(&r[1]) - hex(&r[0])).sum()
}

/// Writes `build/assets/<address>.inc` for each table of the list.
pub fn write(rom: &Rom, root: &Path) -> Result<(), String> {
    let dir = root.join(DIR);
    fs::create_dir_all(&dir).map_err(|e| e.to_string())?;
    for r in tsv(&root.join(LIST)) {
        let (from, to) = (hex(&r[0]), hex(&r[1]));
        let text = table(rom, from, to, &r[2])?;
        let path = dir.join(format!("{from:08X}.inc"));
        if fs::read_to_string(&path).ok().as_ref() != Some(&text) {
            fs::write(&path, text).map_err(|e| e.to_string())?;
        }
    }
    Ok(())
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn writes_the_shortest_number() {
        assert_eq!(float("1".into()), "1.0");
        assert_eq!(float((0.1f32).to_string()), "0.1");
        assert_eq!(float(f32::MAX.to_string()).parse::<f32>(), Ok(f32::MAX));
        assert_eq!(number(&[0xFF, 0xFE], "s16"), "-2");
        assert_eq!(number(&[0, 0xFE], "x16"), "0x00FE");
    }
}
