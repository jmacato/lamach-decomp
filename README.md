# L.A. Machineguns decompilation

This is a matching decompilation of the arcade game L.A. Machineguns: Rage of the Machines (Sega, 1998, Model 3). The C in this repository compiles to the same bytes as the original code in the ROM set. 155 handwritten PowerPC functions have no C.

The repository contains no ROM images. The build needs your own copy of the ROM set `lamachin`.

| Program | Processor | Functions | Source | Code bytes |
|---|---|---|---|---|
| main | PowerPC 603e | 2,607 | C | 778,172 |
| main | PowerPC 603e | 123 | handwritten assembly | 7,468 |
| boot | PowerPC 603e | 32 | handwritten assembly | 1,864 |
| sound | 68000 | 74 | C | 14,798 |
| network | 68000 | 46 | C | 3,102 |

- The build disassembles the handwritten PowerPC functions from your ROM set.
- 134 of the 2,607 functions have inline assembly, most of it for instructions that the compiler cannot generate, for example square root estimates.
- The sound and network programs are handwritten assembly in the original. Their C uses registers as variables. It also has 283 instructions of inline assembly. After the compiler, the build changes some instructions to the forms of the original. `docs/m68k.md` describes these steps.
- The C defines all 949,188 bytes of the constants and of the variables with a start value in the main program. 711,748 of these bytes are large tables of numbers, for example pictures and polygons. The build writes these tables from your ROM set.
- The names of the functions, variables and files are not the original names, because the ROM has no symbols. `docs/names.md` gives their evidence.

## Build

You need:

- macOS on arm64. This project has no test on other systems.
- the Xcode command line tools
- Rust 1.88 or later (tested with 1.99.1)
- an internet connection for the first build
- the ROM set `lamachin.zip`. `config/roms.tsv` lists its files with their CRC-32.

```sh
git clone https://github.com/jmacato/lamach-decomp.git
cd lamach-decomp
cp /path/to/lamachin.zip .
make
```

The first build downloads and builds two versions of GCC and the GNU assembler. The last line is `All programs are equal to the ROM.`

Clone without `--recurse-submodules`. With this option, git downloads more of the GCC history than the build needs.

If the ROM set is in another place, set its path for all commands: `export LAMACHIN_ZIP=/path/to/lamachin.zip`.

The result is `build/link.elf`, with the symbols of the main program, and `build/m68k/sound/program.elf` and `build/m68k/net/program.elf`.

## Folders

| Folder | Content |
|---|---|
| `src/main` | C of the main program |
| `src/data` | tables that belong to no other source |
| `src/sound`, `src/net` | C of the sound program and of the network program |
| `include` | types and declarations |
| `config` | function list, symbols, compiler options, and the limits of code and data |
| `compiler` | GCC as submodules, their patches, and the build scripts |
| `tools` | the program behind `./lamach`, and two check scripts |
| `docs` | notes about the code and the compiler |

The build writes to `rom` (images from your ROM set), `asm` (disassembly), `build` and `tools/lamach/target`. Git ignores these folders.

## Commands

| Command | Use |
|---|---|
| `make` | build everything, and compare all programs with the ROM |
| `make verify` | also check the function list, the disassembly, and that no other ROM holds code |
| `./lamach match [-a] [<source>...]` | compile sources of `src/main`, and print the instructions that differ from the ROM. `-a` prints all instructions |
| `tools/match68.sh [-a] sound\|net [<function>]` | the same for a 68000 program |
| `./lamach where <address>...` | print the source of the function at an address |
| `./lamach peek <address> [<words>]` | print words of the program ROM as hexadecimal, float and text |
| `./lamach rename [sound\|net] <old> <new>` | rename a function, variable or source |
| `./lamach link` | compile all sources of the main program, link them, and compare the image with the ROM |
| `./lamach link68 [sound\|net]` | the same for the 68000 programs |
| `./lamach copies` | compile the functions that have no source of their own from the source of an equal function, and compare them with the ROM |
| `./lamach split` | write the disassembly to `asm` |
| `./lamach tile` | check that the functions fill the code without a gap |
| `./lamach refs` | check that each call and each pointer goes to the start of a function, or to an entry in `config/ppc-entries.tsv` |
| `./lamach livein` | check that each compiled function reads only registers that its caller sets |
| `./lamach decode` | compare the decoder of the tool with `objdump` |
| `./lamach census` | look for code in the data ROMs |

`make toolchain` builds only the compilers and the assemblers. `make lint` checks the Rust code.

## Documents

| Document | Content |
|---|---|
| `CONTRIBUTING.md` | rules, and the steps to change a function |
| `docs/compiler.md` | the compilers, and the evidence for them |
| `docs/functions.md` | passes of the compiler, calls, macros, integer arithmetic, and special functions |
| `docs/control.md` | tests, `switch`, loops, and values without a branch |
| `docs/floats.md` | conversions, constants, float tests, and the absolute value |
| `docs/memory.md` | structures, the stack frame, addresses, `volatile`, and constant tables |
| `docs/registers.md` | how the compiler gives registers, and C forms that change only registers |
| `docs/fields.md` | condition fields, stack arguments, and bit fields |
| `docs/m68k.md` | the C of the two 68000 programs |
| `docs/data.md` | place of the tables |
| `docs/helpers.md` | borders of the original files, and repeated functions |
| `docs/types.md` | shared types, and the casts that stay |
| `docs/names.md`, `docs/unsure-names.md` | evidence for the names, and names without proof |
| `docs/oddities.md` | bugs and other oddities of the original code |

## Function list

`config/functions.tsv` has one line for each function.

| Column | Meaning |
|---|---|
| `image`, `start`, `end`, `bytes` | program, first address, address after the end, and size |
| `kind` | `c`, `c+asm` (C with byte-reversed loads or stores), `asm` (handwritten), `m68k` |
| `evidence` | how other code reaches the function: `call`, `pointer` (data), `address` (built in code), `jump`, `vector`, `none` |
| `callers`, `data_refs`, `code_refs` | number of calls, of pointers in data, and of places where code builds the address |
| `callees`, `tables` | number of functions that it calls, and of its jump tables |
| `same_as` | first function with the same code and the same constants |

## License

GNU AGPL 3.0 only (`AGPL-3.0-only`). See `LICENSE`. If you distribute a modified version, or run one for users over a network, you must release its source under the same license. `NOTICE` lists the parts that keep their own licenses.
