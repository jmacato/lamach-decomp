# Place of the data

These rules say where a table belongs.

## Position

- The compiler writes data in the order of the source. A table of `.rodata` lies between the constants of the function before it and the constants of the function after it. The same is true for `.data`.
- Data in `.rodata` is `const`. Data with a start value that is not `const` is in `.data`.
- The strings of a table follow the table, in reverse order. The strings of a function lie at the place of the function, in the order of their first use.
- The compiler stores equal strings of one file once. Two functions that use the same copy were in one file. Two copies of a string were in two files.
- A file starts at a multiple of 8 if it holds a `double`, and at a multiple of 4 if it does not. The zero bytes in front of it are padding.

## Values that no code reads

- The compiler stores `static const s32 base = 125;`, and also writes the number 125 into the code. A single number that no code reads is often such a constant. Look for the same number in the next functions.
- A formula can leave a constant that the final code does not use. `(-x + 1.0f) * y` stores 1.0, but its code (`fneg` and `fmadds`) does not read it.
- The compiler loads a constant without `static` from memory.

## Files that hold only tables

`docs/helpers.md` lists 12 files that hold only a group of four and tables. The place of the group between two other files is also the place of the tables between the data of these files.

A table between two files can belong to neither of them. If no such group is at that place, the file of the table did not include the header. Its source is in `src/data`.

## Open places

The evidence does not decide these places. The other choice gives the same bytes.

| Item | Place | Other choice |
|---|---|---|
| enemy motions, kinds and models from `000E2C08` | `motion_table.c` and `enemy_kind_table.c` | another border between the two files |
| hit joints and model lists from `000EA1B0` | `joints.c` and `enemy_parts.c` | another border between the two files |
| model table `000CEAE0` | `meshes.c` | `sound.c` or `aim_set.c` |
| sound lists `000DB784` | `sound_test_lists.c` | `aim_set.c` |
| kinds of props `001091B8` | `flak_gun.c` | a file of its own |
| list of game settings `00700000` | `country_page.c` | a file of its own |
| zero vector `007002BC` | `vector.c` | any file from the end of `ground.c` to `vector.c` |
| enemy lists `0071AFAC` | `yosemite_groups.c` | the end of `enemy_group.c` |
| function `memory_test` | a file of its own | `ram_test.c` |
| functions `crt_test_draw_bars` and `crt_test` | two files | one file |

## Tables of numbers

74 large tables of plain numbers are `#include "assets/<address>.inc"` in their sources. The build writes these files from the ROM. `config/assets.tsv` has one line for each of these tables: start, end, and the types of the numbers in one row.
