# Shared types

`include/` holds the types that more than one source file uses. The headers show the members. A name such as `enemy_list` points to the first object of a list, and `older` points to the next one. Sizes are in bytes.

| Header | Type | Size | Object |
|---|---|---|---|
| `matrix.h` | `Matrix`, `Place` | 48, 24 | rotation and position of an object, as a matrix and as angles |
| `message.h` | `Command`, `Argument` | 20, 12 | queue of messages for the game objects. `message_send` adds one, and `message_find` and `message_find_next` find them |
| `result.h` | `StageResult`, `FinalResult` | 60, 44 | results of one player, for a stage and for the game |
| `task.h` | `Task`, `Job` | 16, 32 | start of each block that `task_create_last`, `task_create_before` or `task_create_after` makes. A `Job` waits first, and then has functions for update, draw and end |
| `task.h` | `Tasks` | 16 | `task_list`, the list of all tasks. `task_run_all` calls `run` for each task |
| `task.h` | `Memory` | 4 | start of each block in the `memory` list of a task. The end of the task frees these blocks |
| `heap.h` | `Block`, `Heap` | 12, 12 | `heap`, the free memory for `heap_alloc` and `heap_free` |
| `actor.h` | `Actor` | 92 | start of `Vehicle`, `Prop`, `Enemy` and `Boss`. `Enemy` and `Boss` have more common fields in `FIGHTER` |
| `enemy.h` | `Enemy`, `Part` | 5,072, 284 | list `enemy_list`, made by `enemy_create` and `civilian_create_id` |
| `enemy.h` | `Kind` | 176 | `enemy_kinds[]`, one for each type of enemy |
| `vehicle.h` | `Vehicle` | 328 | list `vehicle_list`, made by `vehicle_create` |
| `vehicle.h` | `VehicleKind` | 40 | `vehicle_kinds[]` |
| `vehicle.h` | `ObjectPlace`, `CarModels` | 52, 32 | places of the objects that break in Yosemite, and the models of a car |
| `boss.h` | `Boss`, `BossPart` | 15,884, 240 | list `boss_list`, made by `boss_create` |
| `boss.h` | `BossKind` | 424 | `boss_kinds[]` |
| `prop.h` | `Prop`, `PropKind` | 148, 96 | list `prop_list`, made by `prop_create` and `prop_create_from_part`, kinds in `prop_kinds[]` |
| `shot.h` | `Shot` | 204 | list `shot_list`, made by `shot_create` |
| `camera.h` | `Camera` | 364 | `camera` |
| `light.h` | `Light` | 64 | `light` |
| `player.h` | `Player` | 40 | `players[2]` |
| `pad.h` | `Pad`, `Axis` | 8, 4 | `pads[5]`, `axes[8]` |
| `zone.h` | `Zone` | 28 | `yosemite_zones[]`, read by `zone_draw` |
| `image.h` | `Image` | 32 | header of a picture for the tile layers, drawn by `image.c` |
| `mesh.h` | `MeshHead`, `MeshFace` | 84, 84 | the faces that the game tests lines against |
| `model.h` | `ModelEntry` | 8 | `model_table[]`, one row for each model number |
| `model.h` | `Polygon`, `Vertex` | 28, 16 | a polygon for the graphics board. Its vertices follow it |
| `layer.h` | `Node` | 40 | one object in the list of the graphics board |
| `layer.h` | `Layer` | 288 | `layers[]`, one for each layer of the picture |
| `gamma.h` | `Color` | 3 | `gamma_normal[]`, `gamma_bright[]` |
| `path.h` | `MotionData`, `CameraPath` | 4, 4 | the words of a model motion and of a camera path |
| `settings.h` | `Settings` | 56 | `game_settings` and `settings_default` |
| `ram.h` | `Ram`, `Chip` | 24, 4 | `ram_test_banks[]` and `chip_test_ram_banks[]`, results in `ram_test_results[]` and `chip_test_ram_results[]` |

The other headers have declarations of functions and tables, constants, macros and inline functions.

`game_task`, `camera_task`, `enemy_task_place`, `civilian_task_place` and `effect_layer_task` point to tasks that `game_init` makes. They mark places in the list of tasks, so they set the order in which the objects run.

`kind` in an `Actor` gives its type (`ACTOR_ENEMY` to `ACTOR_BOSS` in `actor.h`). `actor_find` finds an object by its `id`. `parent` can have any of these types. Before you use a field that is not in `Actor`, test `kind` and cast the pointer.

## Objects with two declarations

For some objects, the declarations in two files give a different type. The source file then has its own declaration:

| Object | Declarations |
|---|---|
| `irq3_time` | `u32` in `irq3_run.c`, `volatile s32` in `irq3_time_measure.c` |
| `country_page_code`, `test_menu_count` | `const` at the definition, and not `const` in `menu.h` |
| `stage_select_time` | `int` in `stage_select.c` (`docs/functions.md`) |
| `fade_from_black_start`, `fade_from_white_start` | no result in `stage_select.c`, result `Job *` in the other files |
| `shape_upload`, `shot_create`, `mat_to_zyx_radians`, `text_job_create` | a pointer parameter is `const` at the definition, and not `const` in `breakable.c`, `train_guns.c` or `la_scenery.c` |

This table does not have the functions with a declaration `f()` in one file and a full prototype in another file. The next table gives the reason for them.

## Casts and pointer steps that stay

Do not replace these forms. The other known forms change the bytes, or C has no other form:

| Form | Reason | Example |
|---|---|---|
| `(Actor *)vehicle`, `(Vehicle *)p->parent` | C has no other way between an object and its common start | `message.c`, `ai.c` |
| `(Fade *)task_create_last(...)` | the function returns a `Task *`, and each source has its own type of task. If it returns `void *`, `game.c` changes | `light_fade_in.c` |
| `extern void f();` in a header or in a source | the callers have `crclr 6`, so the original had no prototype there. If a parameter is an `f32`, `u8` or `s16`, the definition needs a prototype, so the declaration cannot be in its header | `enemy.h`, `boss.h` |
| `*p++` in a copy loop or a byte reader | an index gives other instructions | `backup_read.c`, `texture_half_rgb.c` |
| `(const s16 *)data`, `(const f32 *)turns` | a motion is a run of words with 16-bit angles and floats | `path.c`, `movie.c` |
| `(const s32 *)polygons` | the copy goes word by word. With a `Polygon *` parameter, two instructions change places | `breakable.c` |
| `(u32 *)((u8 *)target + step)` | the step between two rows is in bytes | `font_expand.c`, `image.c` |
| `void *data` | the function works on any memory | `crc16.c`, `backup_read.c` |

The addresses of the chips are only in the macros of the headers.
