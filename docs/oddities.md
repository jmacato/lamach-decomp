# Oddities of the original code

The ROM has these, so the source has them too. Some are bugs of the game. A port can correct them, but this source cannot.

Many functions have no caller. The column `evidence` of `config/functions.tsv` is `none` for a function without any reference. Many tables have no user, for example `unused_layout_1` and `coin_credit_pairs`.

## Library

- `text_printf` reads the precision and ignores it.
- `text_control.c` has a case for `f` that never runs.
- `font_expand_4_colors` uses its parameter `pixels`, but the caller does not give a value for it. The function does not use its sixth parameter.
- `play_timer_start` returns no value when it succeeds.
- `network_test.c` has code that makes the text INITIALIZING BOARD blink. The counter `blink` never changes, so the text does not blink.
- `transfer_le32_to_16` writes words of 32 bits.
- `words_read_le` and `words_write_le` double the address where they must add 4.
- `time_subtract_checked.c` has no borrow.
- `flip_time_measure.c` gives `real3d_start` an argument that the function does not use.
- `tiles_step_clear_16` and `tiles_step_clear_256` do not move the cursor.
- `irq_init` clears interrupt 3 in the high byte, but interrupts 0 to 2 in the low byte.
- `vec_aim_angles` is a copy of `vec_to_angles`.
- `heap_free` tests the address 0 only after the range check, so `heap_free_nothing` never runs. `heap_full_stop` is an endless loop.
- `atan2_angle` adds f5 in its first step (000C651C) and never sets it. So an angle can differ by 1 of 65,536 with the calculation before the call.

## Graphics

- `layer_set_view` takes the tangent of values that are already slopes.
- `render_wait_ready` reads the status once. Without the ready bit it never ends.
- `gamma_table_send` writes `count << 2 | 4` as the packet size. All other packets use `count << 3 | 4`.
- `node_scale_set` shifts the float left by one bit, so 1.0 becomes 0x7F000003.
- `texture_load_top` and `texture_load_whole` skip one more item when the DCT data is bad. A good DCT texture has only one item.
- The loop of `texture_load_whole` sets `words` to the rest of the packet. The function then sends `words + 1` words, so it does not send the full packet.
- `texture_packet_get` ignores its size.
- `texture_unpack_dct` returns -2 for no stream, but `bits_open` never returns 0.
- `static_nodes_load` calculates the start of the next nodes as `words * 4`, but the address counts words and not bytes.
- `chip_test_show` returns before the lines for the RAM when the number of ROMs is 0.
- `model_buffer_init` uses the start of the memory as the buffer for packed models.

## Sound

- `sound_stop` uses the field `channel` of `sound_table`, but this field is 0 in all rows. The command is 01 00, and it sets the master volume to 0. No code calls it.
- `explosion_sound_play` returns for a distance below 120. As a result, five sounds do not play between 40 and 120, although the later tests include these distances.

## Shapes

- `shape_create_blue_model` reads the first word at the start and at the end of a model as pointers. A `&` is missing.
- `mesh_hit_line_simple` uses the filter of the last test when a solid has no cells.
- `line_draw.c` has shape numbers 3844 to 3855, far behind the end of `shape_addresses`.
- `mesh_reflect_view` reads 16-bit angles, but the callers pass 32-bit angles.

## Enemies

- `hit_effect_create` calculates a distance and does not use it.
- `extra_damage` and `extra_stretch` of an enemy always have the value 0. The code reads them.
- `spark_shower_create` gets the life of the enemy as the kind of the shower. A life of 32 gives the shower for armor.
- `formation_places[4]` is equal to `formation_places[3]` (-60, 0, -20). Places 1 and 2 are a pair with x and -x, and so are places 5 and 6.
- `ai_pilot` counts up `ai_count2`, but the other branch halves `ai_count`.
- `ai_shoot_dive` ignores its parameters `aim` and `recoil`.
- `ai_fly_avoid_walls` sets `ray` with the factors 20, 20 and 10. Then it writes `ray` again with 20 for all axes.
- `ai_water_bike_move` does not use the result of a `vec_length`.
- `ai_boss_gunner` clears the velocity two times.
- `ray_hit_enemy` in `gun_ray.c` tests the left leg with the part bits of the right leg. If the right leg is lost, no shot hits the left leg.

## Player

- `player_gun_fire` sets `force.y` two times.
- `player_continue` assigns the score to itself.
- `difficulty_raise_by_lives` and `difficulty_time_update` test `(flags & PLAYER_PLAYING) && (flags & ~PLAYER_OUT)`. After the first test, the second one is always true. `player_die` has the same test.
- `auto_aim_move` limits x with the aim of both axes for a shot, and uses `speed_y` for `speed_x` in the idle part.
- `auto_aim_nearest` calculates a view limit and does not use it.

## Bosses

- `demo_floor_create` tests a pointer that it never sets.
- `boss_part_damage` shows the broken model and the blast also when the part has 10 or more life left.
- `boss_aircraft_update` pushes a matrix before the left gun, but not before the right gun.

## Props

- `prop_run` reads `prop->parent->id` also when the parent is 0.
- `prop_held_draw` pushes a matrix and does not pop it when an enemy holds the object.
- `stage_props.c` calculates angles with 65535 / 360 and not with 65536 / 360.

## Aircraft

- `aircraft_update` reads one entry before the table when the time is a multiple of 3.
- `aircraft_draw` takes the frame of the crew from the frame of the captain. `aircraft_draw` and `aircraft_hull_draw` both draw the propellers.
- `aircraft_idle_create` makes a task with the type `Aircraft`, which is a block for a `memory` list. As a result, `mode` and `time` replace the pointer to the previous task.
- `crew_jump_out_one` sends its message with size 12 for one value.

## Effects

- `debris_run` moves its model but never draws it. The player sees only the smoke.
- `debris_run` and `debris_piece_run` calculate the bounce factor two times. The first value has no use.
- `break_effect_update` passes an effect to `vehicle_mark_removed`, which sets a flag at offset 20. An effect has its `update` pointer there.
- `ship_chain_explosion_run` uses place 14 of a table with 14 entries, so it reads behind the end.
- `explosion_create` uses the new object also when it is 0, so a full task list gives a bad address.
- `explosion_large_run` sets a radius and a rate and does not use them.
- `burning_wreck_run` and `fire_and_smoke_draw` make a random scale and do not use it.

## Light and fog

- `light_fade_in_run` divides integers (`fade->time / FADE_TIME`). The light stays dark for 15 frames and then jumps.
- `fog_set_background` stores the value 256 as 0 in a byte, because its limit test is `> 256`.
- `texture_list_run` has two empty loops that wait (15,000 and 5,000 multiplications).

## Screens

- The old title has the texts "GUNBLADE 2", "A Hard Gun Action" and "Los Angels". The tables of the attract mode do not use it.
- `lives_draw` gets `lives_max` and does not use it.
- `bullet_mark_create` reads the normal before it tests the pointer for 0.
- `name_entry_run` has an empty loop of 65,536 steps and draws 256 empty models.
- `stage_end.c` tests `PLAYER_OUT` of player 2 together with `PLAYER_PLAYING` of player 1.
- `mission_banner_draw` uses `width = x - 7` when the right side of the banner is outside.
- `stage_select.c` reads only the trigger of player 1 in the list of tests.
- `score_popup_add` has no `break` after case 1, so the speed of the default case replaces its own.
- `score_friend_hit` asks for the combo and does not use the answer.
- `ranking_draw_place` sets `place` to 0 when it is 0.
- `extend_book_clear` writes 32 columns, but a row has 31. `extend_book_count_lost_life` permits time 15 in a row of 15 entries.
- The code resets the 22 picture slots `unused_image_1` to `unused_image_22` and does not use them.

## Test pages

- `place_editor_print_list` prints the group of the first entry in every line.
- `place_editor_delete` moves position, normal and type, but not rotation and group.
- `place_editor_turn_camera` uses y and x of the distance for the turn around y.
- `palette_edit` tests `palette_edit_column > 2` after it limits the column to 1.
- `gamma_editor.c` has the words "Editer" and "Liner".

## Los Angeles

- `attract.c` gives `la_scenery_init` a pointer to `attract_path_frame`, which is an integer. `la_scenery.c` reads it as a float.
- `la_draw_demo_city` compares `x` of the last loop step, a difference of two coordinates, with a squared distance.
- `la_toggle_second_road` and `la_toggle_first_road` loop over their own table, but change flags in `la_third_road_cars`.

## Las Vegas

- `vegas_boss_update` reads fields of the list pointer after the loop, when the pointer is 0.
- `vegas_helicopters_update` clears `vegas_helicopters[i]` and then reads its position.
- `vegas_create_boss_helicopters` creates 5 of the 6 places.
- `helicopter_draw` calls `mat_push` where it needs `mat_pop`, in the branch for a broken helicopter.
- `tank_gun_draw`, `tank_turret_draw`, `tank_draw`, `street_car_draw` and `tower_gun_draw` give an integer for a float parameter of `view_has_point_or_near`. `warship_draw` leaves out the third argument.

## Alcatraz

- `alcatraz_create_warships` gives the integer 0 for the float `frame` of `warship_setup`, so the last argument arrives in the wrong place.
- `hovercraft_update` calls `carrier_show_spray` with the arguments in another order (frame, position, rotation) and without a prototype.
- `waterfall_update` reads a hit result that no code sets.

## Yosemite

- The step `TRAIN_BEGIN` of the Yosemite ride has no `break` and continues with `TRAIN_JET_PACKS`.

## Movies

- `movie_la_boss_explosions_create` has a second block that does nothing.
- `DRAW_FLAG` in `movie.c` takes the mesh from frame `% 31` but the number of polygons from frame `% 124 / 4`.
- `movie_opening_la5_scene_draw` creates each effect four times at the same place, because it does not use `i`.
- `movie_vegas_start2_run` gives the table of the models as the table of the shadows.
- The opening for Los Angeles plays cut 3 last. The ending plays the cuts 3 and 4 two times.
- `movie_start` with `MOVIE_ENDING` does not install `movie_run`.

## Last boss

- `alcatraz_boss.c` tests `heavy_sway > -0.05 || heavy_sway < 0.05`, which is always true. With `&&`, it tests for a small value.
- The turn code of `HEAVY_ATTACK` has no effect, because the next line sets `rotation.y`.
- `alcatraz_boss_run` has a debug key. `pads[0].pressed & 4` changes the phase of the boss.
