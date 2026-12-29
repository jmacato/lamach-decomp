//! Headers of the data ROM: one for each bank, with the name, the type and the address of each asset that the C uses.

use crate::layout::tsv;
use std::collections::BTreeMap;
use std::fmt::Write as _;
use std::fs;
use std::path::Path;

const LIST: &str = "config/banks.tsv";
const FOLDER: &str = "build/rom";

/// The header of each bank. The words come from the titles in the ROM, except `movie` for bank 4.
const BANKS: [&str; 6] = ["culling", "motion", "scroll", "collision", "movie", "other"];

/// The C types that have a size in the header.
const SIZED: [&str; 3] = ["ShapeMap", "MeshFace", "u32"];

/// Writes `build/rom/<bank>.h` from `config/banks.tsv`.
pub fn write(root: &Path) -> Result<(), String> {
    let mut texts: Vec<BTreeMap<u32, String>> = vec![BTreeMap::new(); BANKS.len()];
    for row in tsv(&root.join(LIST)) {
        let [bank, address, bytes, ty, name] = &row[..] else {
            return Err(format!("{LIST}: {row:?} does not have five columns"));
        };
        let place = address
            .strip_prefix("0x")
            .and_then(|a| u32::from_str_radix(a, 16).ok())
            .ok_or_else(|| format!("{LIST}: bad address {address}"))?;
        let text = bank
            .parse()
            .ok()
            .and_then(|n: usize| texts.get_mut(n))
            .ok_or_else(|| format!("{LIST}: bad bank {bank}"))?;
        let mut line = format!("#define {name} ((const {ty} *){address})\n");
        if SIZED.contains(&ty.as_str()) {
            let _ = writeln!(line, "#define {name}_size {bytes}");
        }
        text.insert(place, line);
    }
    fs::create_dir_all(root.join(FOLDER)).map_err(|e| e.to_string())?;
    for (name, lines) in BANKS.iter().zip(&texts) {
        let text: String = lines.values().map(String::as_str).collect();
        let path = root.join(FOLDER).join(format!("{name}.h"));
        if fs::read_to_string(&path).ok().as_ref() != Some(&text) {
            fs::write(path, text).map_err(|e| e.to_string())?;
        }
    }
    Ok(())
}
