# Names without proof

The code shows what these symbols do. No text, picture, model or motion of the ROM proves the word. If you find evidence, correct the name (`CONTRIBUTING.md`, "Rename a symbol").

"The word of the authors" means that the use is clear, but the authors can have another name for it. Mercury, Venus, Earth, Mars and Jupiter are chips of the graphics board. `chip_check_ids.c` prints these names.

## Board and library

| Name | Unknown |
|---|---|
| `mercury_set_mode`, instruction `CLEAR_REGISTER` | the effect of the 25 zero bits in the chip |
| `jupiter_write_mode` | why the code inverts bit 0x4000000 before the write |
| `reset_line_pulse` | the chip at bit 0x20 of `FE100008` |
| `gfx_status_*`, `gfx_config_*` | the meaning of each word |
| `SUM_FIRST`, `SUM_LAST`, `SUM_READ` in `memory_test.c` | the effect of these instructions in the chip |
| registers 0x40 and 0x50 in `link_board_init` | the name of each register |
| `eeprom_*`, lines 0x40, 0x10 and 0x01 | which line is the chip select |
| `option` in `LayerMode` and `PlaneStatus` | the effect of these bits |
| `IRQ_0`, `IRQ_2`, `IRQ_3`, `IRQ_5`, `IRQ_7` | the source of each interrupt. The names use the number of the bit |
| `width` in `transfer_add` | its use. The name comes from the order of `transfer_routines` |
| `mode` in `Node` | the effect of these bits |

The other 38 handwritten functions below `00001500` have no name, because no C source uses them.

## Graphics

| Name | Unknown |
|---|---|
| `render_status_bit_23` to `render_status_bit_27`, `render_status_5` to `render_status_8`, `render_counts` | the meaning. The game never uses the values |
| `render_config_set` | its second and third parameters. The calls give 49148, 4 and 0x30000 |
| `gamma_table_reset`, `gamma_table_send` | if the table is for gamma. The values rise from 0 to 255 |
| `reflection_send`, `reflection_update` | if the authors called this a reflection. The functions calculate places in a texture |
| `mat_face`, `mat_face_inverse` | the word of the authors. The matrix turns to a direction |

## Enemies and shots

| Name | Unknown |
|---|---|
| `hit_effect_dust1` to `hit_effect_dust4`, `hit_effect_puff`, `hit_effect_silent` | the surface of each effect. The names describe the look |
| `hit_puff_create` | what the surface 6 is. It can be glass |
| `player_gun_scale` | its purpose. It is always 1.0 |
| `player_gun_ready` | its purpose. The code only writes it |
| `MESSAGE_SPARE` | its purpose. `enemy_run` reads it, but no code sends it |
| `target_flyer_parts`, `target_flyer2_parts`, `marked_flyer_parts` | the role of these enemies in a stage |
| `person1_parts` to `person6_parts` | which person has which number |
| `vehicle_rider_parts` | the enemy type 45. The name comes from its mode |
| `start_pressed_copy` | why the code keeps a copy of `start_pressed` |
| `stage_quiet_times`, `player_hit_counts` | the word of the authors |
| `MF_TURN_AWAY`, `AI_SIDE_WATER` | the word of the authors. The effect is clear |
| `soft_hit_frames`, `explosion_fire_frames`, `effect_*_frames` | the use of the effect kinds 23, 29 to 33, 47, 52, 54, 67, 70, 74 and 75. No code creates them directly |
| `PLACED_*` in `enemy.h` | the word of the authors. The names come from the first AI mode, the body and the parts of the enemy type |

## Bosses, light and score

| Name | Unknown |
|---|---|
| `flash_create` | the scene. No code calls it |
| `debug_freeze` | what set it. `light.c` and `player_status.c` read it, but no code sets it to a value other than 0 |
| `swaying_vehicle_update`, `test_ground_update` | the scene. No code calls them |
| `test_select_update` | the test. The page prints "selectDo", and the function is empty |
| `counter`, `advance`, `focus` and `work` in `Boss` | the word of the authors. Each boss type uses them for something else |
| `palette_*` | the object that has the color. The table of the stage proves the stage |
| `LIGHT_TEST_1`, `LIGHT_TEST_2`, `LIGHT_UNUSED` | the scene. No stage uses these presets |
| `light_blink_*`, `light_flash_*` | the scene. The functions change the spot light of the viewport |

## Screens

| Name | Unknown |
|---|---|
| `image_life_lost` | the object. The picture shows a dark shape like a bullet |
| `image_life_plain`, `image_score_digits_plain`, `image_title_rows`, `image_stage_text` | the picture. The code draws them, but does not load them |
| `target_mark_*` | the purpose of each style |
| `letter_models_1` to `letter_models_5` | if they are five sizes or five colors |
| `attract_part_credit_x`, `attract_price_draw` | the countries 1 and 2. The names come from the texts |
| `SLIDER_DARK_RED` in `menu.h` | the exact color. It is the color word 20 |

## Stages

| Name | Unknown |
|---|---|
| `glass_break_range`, `glass_min_alpha` | the purpose. No code reads these constants |
| `los_angeles_tower_position` | the building. The camera looks at a point at height 747 |
| `los_angeles_helicopter_1_warning`, `vegas_speech_start` | the words of the speech |
| `yosemite_ride_*`, car 1, 3 and 5 of the train | the word of the authors. The names come from the order of the script |
| `carrier_show_spray`, `heavy_draw_spray`, `big_bike_draw_flames` | the word of the authors for the enemy |
| `ride_mark`, `ride_spare_flag`, `ride_command` | the purpose. The code only writes them |
| `ride_default_rate` | the purpose. `ride_start` replaces a value outside the limits, but no code uses the result |
| `la_middle_block_place`, `la_tower_back_place` | the building. The names come from the position |
| `waterfall_*` | the scene. The name comes from the motion |
| `alcatraz_block_*` | the use. No code reads these 7 tables. The names come from the shape of the polygons |
| `health`, `link` and `spare` in `ObjectPlace` (`vehicle.h`) | the purpose. No code reads them |
| `ENEMY_HOVERCRAFT_LEADER`, `ENEMY_HOVERCRAFT_CREW` in `enemy.h` | the word of the authors for the enemy types 45 and 49 |
| `MESSAGE_DROP_PARENT`, `MESSAGE_CALM_DOWN` | the word of the authors. The names come from the effect |
| `aircraft_breakable_update` | the use of prop kind 19. Its models show a barrel, but no code makes this kind |
| `aircraft_spin` | what turns. The angle has no visible use |
| `auto_aim_vehicle_id`, `auto_aim_prop_id` | the purpose. The code only resets them |

## Movies and the last boss

| Name | Unknown |
|---|---|
| `BOSS_MOTION_FLY`, `BOSS_MOTION_LAND`, `BOSS_MOTION_RUSH1`, `BOSS_MOTION_RUSH2` | the word of the authors |
| `SE_MOVIE_VEGAS_1` and similar names in `sound.h` | the content of each sound |
| `FLIPBOOK_WATER_MIST`, `FLIPBOOK_UNDER_WATER` | the word of the authors. The names come from the place of use |
