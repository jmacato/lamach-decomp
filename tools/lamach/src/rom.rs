//! The ROM set, and the memory image that the boot code makes from it.

use crate::layout::{hex, tsv};
use std::fs;
use std::path::{Path, PathBuf};
use std::process::Command;

pub const CROM_BASE: u32 = 0xFF80_0000;
/// Lower addresses hold vectors and variables, and small numbers in data look like pointers to them.
pub const COMPILED_START: u32 = 0x0000_16F0;
pub const TEXT_END: u32 = 0x000C_6710;
pub const RODATA_END: u32 = 0x0017_B294;
pub const DATA_START: u32 = 0x0070_0000;
pub const DATA_END: u32 = 0x0073_3040;
pub const BOOT_START: u32 = 0xFFF0_0000;
pub const BOOT_END: u32 = 0xFFF0_2000;
/// The network program inside the PowerPC text.
const NET_START: usize = 0x000C_2830;
const NET_END: usize = 0x000C_5050;
pub const SOUND_BASE: u32 = 0x0060_0000;

pub struct Rom {
    pub crom: Vec<u8>,
}

impl Rom {
    /// Reads the program image. The first call makes it from the ROM set.
    pub fn load(root: &Path) -> Rom {
        let dir = root.join("rom");
        if !dir.join("crom.bin").exists() {
            extract(root, &dir).unwrap_or_else(|e| {
                eprintln!("{e}");
                std::process::exit(1);
            });
        }
        let crom = fs::read(dir.join("crom.bin")).unwrap();
        Rom { crom }
    }

    /// Offset in the fixed CROM image for an address in initialized memory.
    pub fn offset(addr: u32) -> Option<usize> {
        match addr {
            0..RODATA_END => Some(addr as usize),
            DATA_START..DATA_END => Some((addr - DATA_START) as usize + 0x17_B298),
            CROM_BASE.. => Some((addr - CROM_BASE) as usize),
            _ => None,
        }
    }

    pub fn word(&self, addr: u32) -> Option<u32> {
        let o = Rom::offset(addr)?;
        Some(u32::from_be_bytes(
            self.crom.get(o..o + 4)?.try_into().ok()?,
        ))
    }
}

/// The ROM set: `lamachin.zip` in this folder, or the path in the environment variable `LAMACHIN_ZIP`.
pub fn zip(root: &Path) -> PathBuf {
    std::env::var_os("LAMACHIN_ZIP").map_or_else(|| root.join("lamachin.zip"), PathBuf::from)
}

fn crc32(data: &[u8]) -> u32 {
    let step = |c: u32, _| {
        if c & 1 == 1 {
            c >> 1 ^ 0xEDB8_8320
        } else {
            c >> 1
        }
    };
    let table: Vec<u32> = (0..256).map(|n| (0..8).fold(n, step)).collect();
    !data
        .iter()
        .fold(!0, |c, &b| table[(c as u8 ^ b) as usize] ^ c >> 8)
}

/// Reads one ROM of the set and compares its CRC-32 with `config/roms.tsv`.
pub fn read(root: &Path, number: u32) -> Result<Vec<u8>, String> {
    let zip = zip(root);
    let row = tsv(&root.join("config/roms.tsv"))
        .into_iter()
        .find(|r| r[0].parse() == Ok(number))
        .ok_or(format!("config/roms.tsv has no ROM {number}"))?;
    if !zip.exists() {
        return Err(format!(
            "{} is missing. Put your ROM set there, or set LAMACHIN_ZIP to its path.",
            zip.display()
        ));
    }
    let out = Command::new("unzip")
        .arg("-p")
        .arg(&zip)
        .arg(&row[1])
        .output()
        .map_err(|e| format!("unzip: {e}"))?;
    if out.stdout.is_empty() {
        return Err(format!("{} has no {}", zip.display(), row[1]));
    }
    let sum = crc32(&out.stdout);
    if sum != hex(&row[3]) {
        return Err(format!(
            "{} has the CRC-32 {sum:08X}, not {}. The sources need the set in config/roms.tsv.",
            row[1], row[3]
        ));
    }
    Ok(out.stdout)
}

/// Joins four 16-bit ROMs into one big-endian image. The first ROM holds the last halfword.
fn interleave(roms: &[Vec<u8>]) -> Vec<u8> {
    let mut out = Vec::with_capacity(roms[0].len() * 4);
    for i in (0..roms[0].len()).step_by(2) {
        for r in roms.iter().rev() {
            out.extend([r[i + 1], r[i]]);
        }
    }
    out
}

pub fn swap16(data: &[u8]) -> Vec<u8> {
    data.chunks(2).flat_map(|c| [c[1], c[0]]).collect()
}

/// Writes the program images to `rom/`. `crom.bin` is the last one, because it shows that the others exist.
fn extract(root: &Path, dir: &Path) -> Result<(), String> {
    let roms = (17..=20).map(|n| read(root, n));
    let crom = interleave(&roms.collect::<Result<Vec<_>, _>>()?);
    let sound = swap16(&read(root, 21)?);
    fs::create_dir_all(dir).map_err(|e| e.to_string())?;
    let files = [
        ("net68k.bin", &crom[NET_START..NET_END]),
        ("sound.bin", &sound),
        ("crom.bin", &crom),
    ];
    for (name, data) in files {
        fs::write(dir.join(name), data).map_err(|e| format!("rom/{name}: {e}"))?;
    }
    Ok(())
}

#[cfg(test)]
mod tests {
    #[test]
    fn crc32_of_the_standard_text() {
        assert_eq!(super::crc32(b"123456789"), 0xCBF4_3926);
    }
}
