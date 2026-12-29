# Work on the sources

Write addresses as eight hexadecimal digits with capital letters.

## Rules

- Each change must keep the ROM bytes. `make` must pass.
- If a function does not match, change the C. Do not change the compiler.
- If C can give an instruction, do not write it as inline assembly. `include/asm.h`, `include/special.h` and `include/fast_sqrt.h` hold the permitted cases.
- Three helpers of `include/asm.h` are exceptions: `port_read` and `port_write` for the serial port (`sound_port_init`, `sound_send` and `sound_port_run`), and `float_to_int` (`reflection_update`).
- If `fabs` has different input and output registers, use one of the forms in `docs/floats.md`, "Absolute value with two registers".
- Do not add ROM data to the repository. Do not use code of an emulator or leaked source code.

## Change a function

For a function of the sound or network program, read `docs/m68k.md`.

1. Find the source: `./lamach where 00002D5C` prints `00002D5C: src/main/coin_slot_state.c`.
2. Change the source.
3. Run `./lamach match coin_slot_state`. The argument is the name of the file without `.c`, or the address of its first function.
4. If the output shows differences, change the source again.
5. After a match, run `make`. It also compares the tables, which `./lamach match` does not.

The tool does not compile a source again if nothing changed. To compile all sources again, run `FRESH=1 make`.

In this example, `coin_slot_state` sets `slot` in its declaration:

```c
    s32 state = coins->free_play << 24;
    s32 slot = player;

    if (state)
        return state;
    if (slot)
        slot = coins->individual ? slot : 0;
```

`./lamach match coin_slot_state` prints the ROM on the left and the compiled source on the right. A `|` marks a line that differs:

```
00002D5C coin_slot_state: differs, 11 of 27 lines, the source has 28
 2D5C mr r0, r3                         |
 2D60 lis r9, 0x0                         lis r9, 0x0
 2D64 addi r9, r9, 4820                   addi r9, r9, 4820
 2D68 lbz r3, 32(r9)                    | lbz r0, 32(r9)
 2D6C slwi. r3, r3, 24                  | slwi. r0, r0, 24
 2D70 bnelr                             |
 2D74 mr. r11, r0                       |
 2D78 beq 2D8C                            beq 2D78
                                        | mr r3, r0
                                        | blr
 ...
```

In the ROM, `bnelr` returns `state` first. Then `mr. r11, r0` copies `player` to another register and tests it. So the source sets `slot` after the first `if`:

```c
    s32 state = coins->free_play << 24;
    s32 slot;

    if (state)
        return state;
    slot = player;
    if (slot)
        slot = coins->individual ? slot : 0;
```

The output is then `00002D5C coin_slot_state: match, 108 bytes`.

`docs/functions.md` gives an order for the work on a difference. The table of documents in `README.md` names the notes that explain which C gives which instructions.

## Rename a symbol

1. Run `./lamach rename <old> <new>`, for example `./lamach rename coin_insert coin_take`.
2. Find the old name in the documents with `grep -rnw <old> docs`, and change it.
3. Run `make`.

For a name of a 68000 program, put `sound` or `net` in front of the old name.

The command changes the row in `config/symbols` or `config/banks.tsv`, and the word in `src/` and `include/`. A source file with the old name gets the new name. If the new name is in use, the command stops.

Rename types, members and local variables by hand. `docs/names.md` has the rules for names.

## Move a table

`docs/data.md` gives the rules for the place of a table and its strings.

1. Cut the definition, and put it into the other source. The definitions of a source must have the order of their addresses. If the functions of the old source use the table, declare it there or in a header.
2. Run `make`.

If the place is wrong, `./lamach link` names the table and stops. In this example, `vec_zero` of `vector.c` is at the end of `camera.c`:

```
00026BAC camera: vec_zero is at 007002BC, but the data in front of it in the source ends at 00700828
```

If a value is wrong, it gives the address of the first byte that differs:

```
0001C9FC vector: 2 bytes differ, first at 007002C0 (vec_zero + 4)
```

## Join or split sources

320 sources hold one function each, because nothing shows where the original file starts. If you find evidence for a border, you can join them. `docs/helpers.md` lists the evidence for the borders of files.

- A source with more than one function has a row in `config/files.tsv`: the address of its first function, and the end.
- The functions stand in the order of their addresses.
- `config/symbols` gives a source its name with the row `src_<address><tab><name>`.
- If a function in one file calls a static function in the other file, the border is wrong.

After the change, run `make verify`. If you change `config/ppc-*.tsv` or `config/m68k-*.tsv` and the new function list is correct, copy `build/split/functions.tsv` to `config/functions.tsv`.
