# The compilers

## PowerPC

The program matches with the public source of GCC of 12 April 1996, commit `ae8ff0096b38` in the GCC repository. The submodule `compiler/gcc-powerpc` holds this commit. `compiler/build-gcc.sh` builds it for `powerpc-unknown-sysv4`.

- `compiler/gcc-powerpc.patch` changes places that need a 32-bit host or an old C compiler, and declares the functions that print messages. It also removes six extra lines at the end of `expmed.c`, which do not compile.
- `compiler/xm-host.h` describes the host.
- The GCC history of 1996 does not have `obstack.c` and four other support files. The build takes them from the submodule of GCC 2.8.1.
- The history also does not have the `configure` script of that time. `compiler/build-gcc.sh` does its work.

`config/flags.tsv` gives the options for each address range. Most code uses `-O1`. The code from `000B6A60` to `000BDEFC` uses `-O2`.

Cygnus sold versions of GCC, with a release for each quarter: 96q2 is the release of the second quarter of 1996. It is possible that the game uses such a release. The table shows how many of 55 functions match with the public source before and after two changes.

| Commit | Date | Change | Matches (of 55) |
|---|---|---|---|
| `1ec26da` | 6 March 1996 | direct parent of `b7ff3d8` | 52 |
| `b7ff3d8` | 6 March 1996 | adds scheduling information for PowerPC stores | 55 |
| `cb9e8ad` | 10 May 1996 | direct parent of `fbdc6da` | 55 |
| `fbdc6da` | 10 May 1996 | disables most cases of loop counter elimination in `maybe_eliminate_biv_1` | 54 |

These are the 55 functions:

| | | |
|---|---|---|
| `ai_attack` | `ai_fire_arm_guns` | `ai_fire_launcher` |
| `ai_fire_water_bike_gun` | `ai_look_for_weapon` | `alcatraz_boss_lunatic_ai` |
| `alcatraz_create_gun_towers` | `alcatraz_create_hovercraft` | `attract_loading_init` |
| `attract_old_title_init` | `auto_aim_distance` | `boss_part_damage` |
| `boss_yosemite_update` | `camera_mode_update` | `coin_page_apply_rate` |
| `coin_page_open` | `dct_block_color` | `eeprom_clock` |
| `enemy_list_init` | `explosion_create_low` | `final_result_images_load` |
| `flipbook_create_turned` | `game_page_draw_bar` | `gamma_editor_run` |
| `ground_hit_run` | `job_delete` | `la_create_start_place` |
| `layer_address` | `layer_shake_job_create` | `mat_rotate_yxz` |
| `mat_rotation_and_inverse_radians` | `mat_to_yxz_radians` | `mem_find` |
| `model_draw_prop` | `model_node_free` | `movie_ending_run` |
| `moving_model_update` | `node_draw_list` | `number_to_text_zeros` |
| `ray_hit_boss` | `ride_get_position` | `ride_set_zoom` |
| `score_enemy_hit` | `sound_queue_space` | `stage_end_result_done` |
| `stage_next_state` | `stage_select_play_counts_set` | `stage_test_2_run` |
| `text_write_16_colors` | `texture_send_vrom` | `tiles_step_column_up_256` |
| `valley_start` | `warship_update` | `yosemite_boss_camera_run` |
| `yosemite_car_1_opens` |  |  |

Cygnus releases from that period:

| Release | Result |
|---|---|
| 96q1 | Too old. GCC got 63 message texts between 15 December 1995 and 25 January 1996. The version for the Sega Saturn (`SOA-960412`) has only one of them. |
| 96q2 | Fits the dates. No copy of it is known, so there is no test. |
| 96q3 | Too new. Its source (`SOA-960904`) has the conversion code of 15 May 1996, and 9 of the 55 functions do not match with it. |

## 68000

The sound and network programs are handwritten assembly. So their C does not show which compiler the authors had, and the compiler here is only a tool: GCC 2.8.1 for `m68k-unknown-aout`, from the submodule `compiler/gcc-m68k`. `compiler/gcc-m68k.patch` adds one option for the first field of a structure. After the compiler, `tools/lamach/src/style68.rs` changes some instructions to the forms that the authors used. `docs/m68k.md` describes both.

## Assemblers

`compiler/build-binutils.sh` downloads GNU binutils 2.43.1, checks its SHA-256, and builds it for `powerpc-eabi` and `m68k-elf`.
