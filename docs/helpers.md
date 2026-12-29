# Helper functions and copies

## The group of four

Four small functions follow each other in this order, for example at `00008D98`. The group occurs 111 times in `main` (444 functions, 20,424 bytes).

| Position | Example | Bytes | Name in `include/translate.h` | C |
|---|---|---|---|---|
| 1 | `00008D98` | 44 | `translate` | `mat_translate(v->x, v->y, v->z);` |
| 2 | `00008DC4` | 44 | `translate_back` | `mat_translate_back(v->x, v->y, v->z);` |
| 3 | `00008DF0` | 48 | `translate_flip_z` | `mat_translate(v->x, v->y, -v->z);` |
| 4 | `00008E20` | 48 | `translate_back_flip_z` | `mat_translate_back(v->x, v->y, -v->z);` |

- `v` is a pointer to three floats. `mat_translate` is in the handwritten matrix library and moves the current matrix by x, y and z. `mat_translate_back` is an entry in front of it that changes the sign of x, y and z, so it moves in the opposite direction.
- They are static functions that are not inline, in a header that 111 source files include. With `-O1` and `-O2`, the compiler writes an unused static function to the output. It drops an unused `static __inline__` function.
- The header comes before the functions of the file, so each group starts a source file. The file ends at or before the next group.
- Code calls 17 of the 444 functions (for example in `ai.c`, `motion.c` and `movie.c`). Each caller is between the group and the next group, so it is in the same source file. This agrees with static functions.
- 11 groups have another group directly after them (`fog_tables.c`, `motion_table.c`, `enemy_kind_table.c`, `joints.c`, `enemy_parts.c`, `vehicle_kinds.c`, `effect_frames.c`, `letter_models.c`, `boss_kinds_table.c`, `yosemite_groups.c`, `boss_motions.c`). `image_data.c` has the last group. These 12 files have no other functions. They hold tables (`docs/data.md`).
- Files without the header have no mark. The longest distance between two groups is from `ai.c` to `motion.c` (61,656 bytes). `ai_vehicle_ride` calls a function of the first group, so it is in `ai.c`.

`config/files.tsv` lists the 111 files with a group, and 10 joined files without the header. A file with a group holds the group and the functions up to the next group. The last file with a group ends at `000B1FA8`. The 111 files hold 1,768 functions after the groups of four.

The compiler writes the constants of a file in the order of the functions. No gap between the constants of a file has data that only another file uses.

## Other repeated functions

66 other compiled functions have copies. Together with their copies, they are 293 functions. They do not come from a shared header:

- A header puts its functions at the same place in each file. Of the 66, only `model_drawing_stop` has more than one copy directly after a group of four: `civilian_list_init` in `civilian.c` and `shot_list_init` in `enemy_shot.c`. It occurs 30 times in other places.
- Another file calls at least 102 of the 293 functions. It cannot call a static function.
- 137 of the 293 have 16 bytes or less, for example a function that sets one global to 0, or that returns one global. Different variables or callees make them different functions.

`heap_free_nothing` and 48 copies are one `blr`: `void f(void) {}`. Data points to 15 of them, code calls 13, code takes the address of 8 others, and 13 have no reference. `00000C04` and `FFF00734` have the same bytes, but they are handwritten.

## Equal code words

Two functions can have the same code words, except for the addresses, and still be different functions:

- `los_angeles_ride_fast` stores 1.0 and `los_angeles_ride_slow` stores 0.75.
- `translate` calls `mat_translate`, and `translate_back` calls `mat_translate_back`.

So `./lamach copies` also compares the values of the constants. If a function calls A two times, its copy must call one function two times.
