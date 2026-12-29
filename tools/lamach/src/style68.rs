//! The style of the author of the 68000 programs, where GCC writes the same step in another way.
//!
//! A source can also ask for a form. It puts one of these lines into the output of the compiler:
//! `| far` (the next branch is long), `| jump` (the next call is a jump), `| falls` (the next call is the function that
//! follows), `| end` (the next `rts` is not there), `| separate` (the next jump stays apart from the branch before it) and
//! `| interrupt` (the next function returns from an interrupt).

use std::iter::Peekable;

/// Text of an instruction after its name: `#1,d7` for `subqw #1,d7`.
fn operands<'a>(line: &'a str, name: &str) -> Option<&'a str> {
    line.trim().strip_prefix(name)?.strip_prefix(' ')
}

/// The target when the next lines are the rest of a `dbf` loop: `cmpw #-1,d7` and `jne L1`.
fn loop_target<'a>(
    rest: &Peekable<impl Iterator<Item = &'a str> + Clone>,
    register: &str,
) -> Option<&'a str> {
    let mut rest = rest.clone();
    let compare = operands(rest.next()?, "cmpw")?;
    (compare.strip_prefix("#-1,")? == register).then_some(())?;
    operands(rest.next()?, "jne")
}

/// One instruction in the style of the author. `compare` tells that the instruction before it was a compare.
fn instruction(line: &str, compare: bool) -> String {
    let Some((name, rest)) = line.trim().split_once(' ') else {
        return line.to_string();
    };
    let same = || rest.split_once(',').filter(|(a, b)| a == b);
    let name = match name {
        "jlt" if !compare => "jmi",
        "jge" if !compare => "jpl",
        "st" => return format!("\tmoveb #255,{rest}"),
        "addl" if rest.starts_with('d') && same().is_some() => {
            return format!("\tlsll #1,{}", same().unwrap().0);
        }
        "addb" | "addw" | "addl" if rest.starts_with("#-") => {
            return format!("\tsub{} #{}", &name[3..], &rest[2..]);
        }
        _ => return byte_constant(name, rest).unwrap_or(line.to_string()),
    };
    format!("\t{name} {rest}")
}

/// `moveb #-15,d0` is `moveb #241,d0`. The assembler stores a byte in 16 bits, and the upper half is different.
fn byte_constant(name: &str, rest: &str) -> Option<String> {
    let (number, place) = rest.strip_prefix("#-")?.split_once(',')?;
    let number: u32 = number.parse().ok()?;
    let byte = name.ends_with('b') && number <= 128;
    byte.then(|| format!("\t{name} #{},{place}", 256 - number))
}

/// A branch with a distance of 16 bits.
fn far(line: &str) -> String {
    let line = line.trim();
    let line = line.strip_prefix("jb").or(line.strip_prefix('j'));
    let (name, target) = line.and_then(|l| l.split_once(' ')).unwrap_or_default();
    format!("\tb{name}w {target}")
}

/// Two lines `jeq L1` and `jra _f` in front of the label `L1` are one line: `jne _f`.
fn join_condition(out: &mut String, label: &str) {
    let mut last = out.trim_end().rsplitn(3, '\n');
    let (jump, condition) = (last.next(), last.next());
    let jump = jump.and_then(|l| l.trim().split_once(' '));
    let condition = condition.and_then(|l| l.trim().split_once(' '));
    let (Some((name, target)), Some((test, over))) = (jump, condition) else {
        return;
    };
    let pairs = [
        ("jeq", "jne"),
        ("jlt", "jge"),
        ("jmi", "jpl"),
        ("jgt", "jle"),
        ("jcc", "jcs"),
        ("jhi", "jls"),
    ];
    let other = pairs.iter().find_map(|(a, b)| match test {
        t if t == *a => Some(*b),
        t if t == *b => Some(*a),
        _ => None,
    });
    let Some(other) = other.filter(|_| over == label) else {
        return;
    };
    let line = format!("\t{other} {target}");
    let line = if name == "braw" { far(&line) } else { line };
    out.truncate(last.next().map_or(0, |l| l.len() + 1));
    out.push_str(&line);
    out.push('\n');
}

/// `cmpb #239,d0` in front of `jhi` or `jls` is `cmpb #240,d0` for the author, with `jcc` or `jcs`.
fn next_value(line: &str) -> Option<String> {
    let (name, rest) = line.trim().split_once(" #")?;
    let (number, place) = rest.split_once(',')?;
    let number: i64 = number.parse().ok()?;
    name.starts_with("cmp")
        .then(|| format!("\t{name} #{},{place}", number + 1))
}

/// The output of the compiler in the style of the author.
pub fn style(text: &str) -> String {
    let mut out = String::with_capacity(text.len());
    let plain: Vec<&str> = text.lines().filter(|l| l.trim() != ".even").collect();
    let mut lines = plain.iter().copied().peekable();
    let (mut compare, mut long, mut limit) = (false, false, false);
    let (mut interrupt, mut next_interrupt, mut inline) = (false, false, false);
    while let Some(line) = lines.next() {
        let l = line.trim();
        let mut put = |line: &str| {
            out.push_str(line);
            out.push('\n');
        };
        if let Some(form) = l.strip_prefix("| ") {
            match form {
                "far" => long = true,
                "interrupt" => next_interrupt = true,
                "end" => {
                    while lines.next_if(|l| l.starts_with('#')).is_some() {}
                    lines.next_if(|l| l.trim() == "rts");
                }
                "jump" | "falls" => {
                    let call = lines.by_ref().find(|l| operands(l, "jbsr").is_some());
                    let target = operands(call.unwrap_or_default(), "jbsr").unwrap_or_default();
                    if form == "jump" {
                        let jump = format!("\tjra {target}");
                        put(&if long { far(&jump) } else { jump });
                        long = false;
                    }
                    while lines.next_if(|l| l.starts_with('#')).is_some() {}
                    lines.next_if(|l| l.trim() == "rts" || operands(l, "jra").is_some());
                    if form == "jump" {
                        let label = lines.peek().and_then(|l| l.strip_suffix(':'));
                        join_condition(&mut out, label.unwrap_or_default());
                    }
                }
                _ => put(line),
            }
            continue;
        }
        if l.starts_with('#') {
            inline = l == "#APP";
            continue;
        }
        if l.is_empty() || l.starts_with(['.', '|']) || l.ends_with(':') {
            if !inline && l.ends_with(':') && ["_fn_", "_loc_"].iter().any(|k| l.starts_with(k)) {
                interrupt = std::mem::take(&mut next_interrupt);
            }
            put(line);
            continue;
        }
        if let Some(register) = operands(line, "subqw").and_then(|o| o.strip_prefix("#1,"))
            && let Some(target) = loop_target(&lines, register)
        {
            put(&format!("\tdbf {register},{target}"));
            lines.nth(1);
            continue;
        }
        if interrupt && l == "rts" {
            put("\trte");
            continue;
        }
        let instructions = |l: &&str| !l.starts_with('#') && !l.starts_with('|');
        let next = lines.clone().find(instructions).map(str::trim);
        let unsigned = next.is_some_and(|l| l.starts_with("jhi ") || l.starts_with("jls "));
        if let Some(made) = next_value(line).filter(|_| unsigned) {
            put(&made);
            (compare, limit) = (true, true);
            continue;
        }
        let branch = l.starts_with('j') && !l.starts_with("jmp");
        let mut made = instruction(line, compare);
        if limit {
            made = made.replace("jhi ", "jcc ").replace("jls ", "jcs ");
        }
        if branch && long {
            made = far(&made);
            long = false;
        }
        put(&made);
        if !branch {
            limit = false;
            compare = l.starts_with("cmp");
        }
    }
    out
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn a_test_and_a_compare_have_other_branches() {
        let text = "\ttstb a0@\n\tjlt L1\n\tcmpb d0,d1\nL2:\n\tjge L2\n";
        assert_eq!(
            style(text),
            "\ttstb a0@\n\tjmi L1\n\tcmpb d0,d1\nL2:\n\tjge L2\n"
        );
    }

    #[test]
    fn an_unsigned_limit_is_the_first_value_outside() {
        assert_eq!(
            style("\tcmpb #239,d0\n| far\n\tjhi L1\n\tcmpw d1,d0\n\tjhi L1\n"),
            "\tcmpb #240,d0\n\tbccw L1\n\tcmpw d1,d0\n\tjhi L1\n"
        );
        let signed = "\tcmpb #7,d0\n\tjle L1\n";
        assert_eq!(style(signed), signed);
    }

    #[test]
    fn single_instructions() {
        let text = "\tst a0@\n\tcmpb #-1,d0\n\taddw #-3136,d0\n\taddl d1,d1\n\taddw d1,d1\n";
        assert_eq!(
            style(text),
            "\tmoveb #255,a0@\n\tcmpb #255,d0\n\tsubw #3136,d0\n\tlsll #1,d1\n\taddw d1,d1\n"
        );
    }

    #[test]
    fn a_count_down_loop_is_one_instruction() {
        assert_eq!(
            style("\tsubqw #1,d7\n\tcmpw #-1,d7\n\tjne L3\n\trts\n"),
            "\tdbf d7,L3\n\trts\n"
        );
        let other = "\tsubqw #1,d7\n\tcmpw #-1,d6\n\tjne L3\n";
        assert_eq!(style(other), other);
    }

    #[test]
    fn forms_that_a_source_asks_for() {
        assert_eq!(
            style("| far\n\tjeq L1\n\tjeq L1\n"),
            "\tbeqw L1\n\tjeq L1\n"
        );
        assert_eq!(style("| far\n\tjbsr _f\n"), "\tbsrw _f\n");
        assert_eq!(style("| jump\n\tjbsr _f\n\trts\n"), "\tjra _f\n");
        assert_eq!(
            style("\ttstb d0\n\tjeq L1\n| jump\n\tjbsr _f\n\trts\nL1:\n"),
            "\ttstb d0\n\tjne _f\nL1:\n"
        );
        assert_eq!(
            style("\tjmp a0@\n| end\n#NO_APP\n\trts\nL1:\n"),
            "\tjmp a0@\nL1:\n"
        );
        assert_eq!(style("| falls\n#NO_APP\n\tjbsr _f\n\tjra L2\n"), "");
        assert_eq!(
            style("| interrupt\n_fn_1:\n#APP\n_loc_2:\n#NO_APP\n_x:\n\trts\n_loc_3:\n\trts\n"),
            "_fn_1:\n_loc_2:\n_x:\n\trte\n_loc_3:\n\trts\n"
        );
    }
}
