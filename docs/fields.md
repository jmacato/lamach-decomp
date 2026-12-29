# Condition fields, stack arguments and bit fields

This note has the C for instructions and stack places that a reader of the machine code does not recognize at once.

## Arguments and stack

- `cc1` stops without a message if a function calls itself with an integer for a pointer parameter (`enemy_weapon_search`). Cast the arguments of such calls.
- Parameters 9 and up are at `frame + 8 + 4n(r1)` in the called function. In the caller, they are at `8 + 4n(r1)` (`jtag_transfer` and its caller `polygon_ram_set_writable`). The compiler rounds their space up to 16 bytes and not to 8 (`mercury_write_mode`, `jupiter_write_mode`).
- `addi rX,r1,n` can be an address inside a structure on the stack. A structure of more than 8 bytes starts at 8 + 16 * n. `settings_save` uses 20 and 22, which are members of the structure at 8.
- A word that a conversion from float to integer uses is never part of a structure. So an object after this word is a different object (`movie_la_boss_explosions_create`).
- Stack words that the code writes, but whose address it does not use, are one structure (`tank_turret_aim`). The compiler puts a structure of one word into a register and removes the stores.
- If the next called function reads no stack words, `stfs` to 8, 12 and 16(r1) is a local `Vec` (`way` in `car_draw`).
- After f1 to f8, `f32` arguments go to r3 to r10, and then to the stack. `layer_set_projection` has 17 of them.
- `sin_angle` is a second entry of `cos_angle`, and takes the same register r3. `mat_load` is a second entry of `mat_load_parent`, and has an argument that the first entry does not have.
- `docs/functions.md` has the rules for `crclr 6` and `crset 6` in front of a call.

## Branches

- A comparison can set a condition field that is not cr0. `cror`, `crnor` and `mcrf` make a new condition from an old one. `mfcr` with `rlwinm rA,rD,sh,31,31` reads one bit, and more than one `rlwinm` can use one `mfcr`.
- In `if (a) { x; if (b) y; } else { z; if (c) y; }`, each arm sets the condition, and one arm jumps to the branch of the other. The branch is a part of each arm. The conditional expression in `view_has_point_or_near` has the same form (`docs/control.md`).
- A call after two arms, whose result the next instruction tests with `mr.`, stands one time in the source. Its arguments are variables. `combine` joins the `mr` and the test only in one basic block.

## Bit fields

| Machine code | C |
|---|---|
| `lwz; rlwimi; stw` on one word | an assignment to a bit field in memory, `layers[layer_number - 1].next = LAYER_WORD(layer_number);` (`layer_create`) |
| `lwz; rlwinm r0,r0,8,26,31` | a read of a bit field at the top of a word. A shift with a mask gives `lbz; rlwinm` |
| two loads of one word | two reads of bit fields, `face->hazard` and `face->material` (`ground_face_surface`) |
| `li r9,6; rlwimi` | a constant for a bit field, `viewport->spot_color = SPOT_YELLOW;` (`light_blink_draw`). The mask form gives `rlwinm; ori` |
| `li; and; ori` on the loaded word | a constant for one field, `node_state.mode = NODE_WITH_MATRIX;` (`node_draw_model`). The pass `combine` takes the set bits out of the mask |
| `stb` or `sth` | a field of 8 or 16 bits on a byte or half word limit |
| `lwz; rlwinm 0,0,23; stw` | `game_flags &= ~GAME_END_ALL;`, which is `~0xFF`, on the full word (`stage_end_name_entry_run`) |
| one `rlwinm` that clears the place of two fields | two assignments of fields with constants |
| `slwi 30; rlwimi` of one value | a chained assignment to signed fields of 2 bits, `layer_current->mode.number = layer_current->mode2.number = number;` (`layer_set_mode`). Fields of 1 bit give `slwi 31; srawi 31; rlwimi` |
| `rlwinm r11,r11,0,28,26` | `layer_current->node.mode &= ~NODE_AT_POSITION;` (0x10) on a field of 10 bits (`layer_set_matrix`), or a clear of a field of 1 bit |

- `v = (v & M) | (x << n)` on one variable also gives `rlwimi`, if the compiler knows that the value has no bits in `M`. Else the result is `and; or`.
- A mask in the source stays as `clrlwi` or `rlwinm` in front of the `rlwimi`. If the ROM has none, the source has no mask (`tiles_step_bytes_256`, `tiles_step_column_down_256`).
- `cell <<= 16; pair.word = (pair.word & 0xFFFF) | (cell & 0xFFFF0000);` keeps `slwi` and `rlwimi` as two instructions, because the variable changes (`tiles_step_block_16`).
- A variable that gets its value from an inline assembly function (`load_word`) must use the mask form, `pair = (pair & 0xFFFF) | cell << 16;`. With a union, the compiler adds an `mr` (`put_cell` in `text.h`, which `tile_write` uses).
- In an assignment to a field in memory, the value comes first, then the load of the word. Two fields of one word have one `stw`, because `flow.c` deletes the first store (`layer_create`). A load between the two keeps both stores (`light_flash_draw`).
- `node_state.serial = node_serial++; node_state.mode = NODE_WITH_POSITION;` with fields of 22 and 10 bits gives `slwi 10; ori 18` (`node_draw_model_at`). `node_serial++ << 10 | 18` gives the same instructions with other registers.
- A bit field of a global structure must be a member of this structure. A cast of the address of the word gives a second `lis` (`node_color_table_set`).
- With `-O2`, the scheduler moves the `rlwimi` up. The place of the statement is the `stw` (`static_node_create`).
