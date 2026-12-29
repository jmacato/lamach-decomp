# Names

The ROM holds no symbol table, so nobody knows the names that the authors used. A name says what the code does. It comes from evidence: text in the ROM, pictures, tables of the game, or the logic.

## Names and symbols

The machine code keeps symbols with addresses (`fn_0001B074`, `dat_00733C74`). `config/symbols/<topic>.tsv` gives each symbol its readable name, and a row `src_<address>` gives a source file its name. The build puts these names in `build/names.h`, and the preprocessor changes each readable name back to its symbol. Because of this, a source can use both forms, and a new name cannot change the machine code.

A topic is a group of source files, for example `ai` or `screen`. A symbol with a readable name has one row, in one topic. `config/symbols/core.tsv` holds shared symbols, for example the matrix functions. `config/banks.tsv` has the names of the assets in the data ROM.

`CONTRIBUTING.md` has the steps to rename a symbol.

The names of the two 68000 programs follow the same style. They are in `config/symbols68`. `docs/m68k.md` describes the sources.

## Style

- Functions and variables: small letters with underscores, the subject first: `enemy_create`, `boss_parts_draw`, `camera_shake_up`, `stage_number`.
- Types: one capital letter for each word: `Enemy`, `BossPart`. Constants: capital letters: `AI_MOVE`, `HEAVY_RUSH`.
- Use the words of the ROM where it has them. The stages are 1 Los Angeles, 2 Las Vegas, 3 Valley of Fire, 4 Alcatraz and 5 Yosemite. Stage 6 is a test. The menu of the debug pages lists them in another order.
- `x_create` makes an object and returns it. `x_create_id` also makes an object, but returns its number.
- `x_run` is the function that its task calls in each frame.
- `x_update` moves the object, `x_draw` draws it, and `x_end` removes it.

The data ROM has six banks. Five start with a title, and bank 4 has it after the textures. The constants `BANK_...` in `game.h` use these words. Bank 4 is `BANK_OPENING`, because it also holds the scenes of the opening movie. Its header is `build/rom/movie.h`.

| Bank | Title |
|---|---|
| 0 | `Gunblade2 _ Culling Bank` |
| 1 | `Gunblade2 _ Motion Bank` |
| 2 | `Gunblade2 _ Scroll Bank` |
| 3 | `Gunblade2 _ Collision Bank` |
| 4 | `Gunblade2 _ Texture 0 Bank`, at `FF2D5418` |
| 5 | `Gunblade2 _ Other Data Bank` |

Bank 0 has two more titles: `Gunblade2 _ Collision2 Table` at `FF0B3618` and `Gunblade2 _ Camera Table` at `FF2AF45C`. A title has 32 characters and ends with spaces. No code reads the titles. `Gunblade2` is the name of the game during its development.

These words also come from the ROM:

| Text in the ROM | Names |
|---|---|
| debug page of the last boss: `Life`, `Dist`, `angry`, `fear`, `AIcnt`, `AIVect`, `AISTATE`, `NOWMDOE` (the ROM has this spelling), `EndPose` | `life`, `distance`, `angry`, `fear`, `ai_count`, `ai_vector`, `ai_state`, `now_mode`, `end_pose` |
| debug page of the enemies: `AI_NOMOVE`, `AI_NIGE` (escape), `AI_YARARE` (hit) | constants in `enemy.h` |
| the same page: `HEAVY_...`, `LUNATIC_...` | constants in `ai.h` |
| `MAX CHAIN`, `DAMAGES SUFFERED`, `CASUALTIES` (picture of the result page) | `max_chain`, `damages`, `casualties` |
| `COIN CREDITS`, `SERVICE CREDITS`, `TOTAL TIME`, `PLAY TIME` (bookkeeping page) | `coin_credits`, `service_credits`, `total_time`, `play_time` |
