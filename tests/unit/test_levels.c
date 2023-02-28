/*
** EPITECH PROJECT, 2023
** my_sokoban
** File description:
** Unit tests (bonus): every level of the page is solvable, and its shipped
** solution solves it through the rules of the game, in the fewest moves,
** never judged lost on the way; each trap of tests/fixtures/traps.tsv loses
** its level on its very last move
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "deadlock_parts.h"
#include "helpers.h"
#include "loader.h"
#include "solver.h"

static const char INDEX[] = "bonus/levels/index.tsv";
static const char TRAPS[] = "tests/fixtures/traps.tsv";
static const size_t MAX_STATES = 20000000;

typedef struct level_s {
    char file[64];
    char name[64];
    char solution[2048];
} level_t;

static size_t read_index(level_t *levels, size_t capacity)
{
    FILE *index = fopen(INDEX, "r");
    char line[2304];
    size_t count = 0;

    cr_assert_not_null(index, "cannot open %s", INDEX);
    while (fgets(line, sizeof(line), index) != NULL && count < capacity) {
        if (line[0] == '#' || line[0] == '\n')
            continue;
        cr_assert_eq(sscanf(line, "%63[^\t]\t%63[^\t]\t%2047s",
            levels[count].file, levels[count].name, levels[count].solution),
            3, "bad line in %s: %s", INDEX, line);
        count++;
    }
    fclose(index);
    return count;
}

static void open_level(const level_t *level, map_t *map)
{
    char path[128];
    char *text;
    size_t length;
    map_report_t report;

    snprintf(path, sizeof(path), "bonus/levels/%s", level->file);
    cr_assert_eq(load_file(path, &text, &length), LOAD_OK, "%s", path);
    cr_assert_eq(map_parse(map, text, length, &report), MAP_OK, "%s", path);
    free(text);
}

static direction_t direction_of(char move)
{
    const char *letters = "udlr";
    const char *found = strchr(letters, move | 0x20);

    cr_assert_not_null(found, "unknown move '%c'", move);
    return (direction_t)(found - letters);
}

/* Each lowercase letter must walk, each uppercase one push, the last one win. */
static void replay(const level_t *level, game_t *game)
{
    size_t length = strlen(level->solution);
    move_t expected;

    for (size_t i = 0; i < length; i++) {
        cr_assert_eq(game_status(game), GAME_PLAYING, "%s: over before move "
            "%zu", level->name, i + 1);
        expected = level->solution[i] >= 'a' ? MOVE_WALKED : MOVE_PUSHED;
        cr_assert_eq(game_move(game, direction_of(level->solution[i])),
            expected, "%s: move %zu", level->name, i + 1);
    }
    cr_assert_eq(game_status(game), GAME_SOLVED, "%s: not solved",
        level->name);
}

Test(levels, each_solution_solves_its_level, .timeout = 600)
{
    static level_t levels[32];
    size_t count = read_index(levels, 32);
    map_t map;
    game_t game;

    cr_assert_geq(count, 10, "expected at least 10 levels");
    for (size_t i = 0; i < count; i++) {
        open_level(&levels[i], &map);
        cr_assert(game_init(&game, &map));
        cr_assert_eq(game_status(&game), GAME_PLAYING);
        replay(&levels[i], &game);
        game_free(&game);
        map_free(&map);
    }
}

Test(levels, no_solution_is_shorter, .timeout = 600)
{
    static level_t levels[32];
    size_t count = read_index(levels, 32);
    map_t map;
    solution_t best;

    for (size_t i = 0; i < count; i++) {
        open_level(&levels[i], &map);
        cr_assert_eq(solve(&map, MAX_STATES, &best), SOLVE_FOUND, "%s",
            levels[i].name);
        cr_assert_eq(best.length, strlen(levels[i].solution),
            "%s: %zu moves shipped, %zu possible", levels[i].name,
            strlen(levels[i].solution), best.length);
        solution_free(&best);
        map_free(&map);
    }
}

Test(solver, proves_a_level_impossible)
{
    board_t b;
    solution_t none;

    board_open(&b, "######\n#P X #\n#   O#\n######\n");
    cr_assert_eq(solve(&b.map, 1000, &none), SOLVE_IMPOSSIBLE);
    board_close(&b);
    board_open(&b, "#######\n#P    #\n# XXX #\n# OOO #\n#     #\n#######\n");
    cr_assert_eq(solve(&b.map, 3, &none), SOLVE_LIMIT);
    board_close(&b);
}

Test(levels, no_move_of_a_solution_is_judged_lost, .timeout = 600)
{
    static level_t levels[32];
    size_t count = read_index(levels, 32);
    map_t map;
    game_t game;
    analysis_t analysis;

    for (size_t i = 0; i < count; i++) {
        open_level(&levels[i], &map);
        cr_assert(game_init(&game, &map));
        cr_assert(analysis_init(&analysis, &map, ANALYSIS_BUDGET));
        cr_assert_neq(analysis_check(&analysis, &game), VERDICT_LOST);
        for (size_t m = 0; levels[i].solution[m] != '\0'; m++) {
            game_move(&game, direction_of(levels[i].solution[m]));
            cr_assert_neq(analysis_check(&analysis, &game), VERDICT_LOST,
                "%s: judged lost after move %zu", levels[i].name, m + 1);
        }
        cr_assert_eq(game_status(&game), GAME_SOLVED);
        analysis_free(&analysis);
        game_free(&game);
        map_free(&map);
    }
}

/* loss_t by the names of traps.tsv, which are those of the page. */
static loss_t loss_named(const char *name)
{
    static const char *const NAMES[] = { "none", "stuck", "corner", "wall",
        "dead-square", "frozen", "diagonal", "matching", "corral", "search" };

    for (size_t i = 0; i < sizeof(NAMES) / sizeof(NAMES[0]); i++)
        if (strcmp(NAMES[i], name) == 0)
            return (loss_t)i;
    cr_assert_fail("unknown loss %s", name);
    return LOSS_NONE;
}

/* Plays MOVES; every move but the last leaves the level winnable, the last loses it. */
static void spring(const level_t *trap, loss_t expected)
{
    map_t map;
    map_t now;
    game_t game;
    analysis_t analysis;
    solution_t none;
    size_t last = strlen(trap->solution) - 1;

    open_level(trap, &map);
    cr_assert(game_init(&game, &map));
    cr_assert(analysis_init(&analysis, &map, ANALYSIS_BUDGET));
    for (size_t m = 0; m < last; m++) {
        game_move(&game, direction_of(trap->solution[m]));
        cr_assert_neq(analysis_check(&analysis, &game), VERDICT_LOST,
            "%s: lost after move %zu already", trap->file, m + 1);
    }
    cr_assert_eq(game_move(&game, direction_of(trap->solution[last])),
        MOVE_PUSHED, "%s: the last move must push", trap->file);
    cr_assert_eq(analysis_check(&analysis, &game), VERDICT_LOST, "%s: %s",
        trap->file, trap->solution);
    cr_assert_eq(analysis.loss, expected, "%s: %s", trap->file, trap->name);
    now = map;
    now.boxes = game.boxes;
    now.player = game.player;
    cr_assert_eq(solve(&now, MAX_STATES, &none), SOLVE_IMPOSSIBLE);
    solution_free(&none);
    analysis_free(&analysis);
    game_free(&game);
    map_free(&map);
}

Test(levels, each_trap_loses_its_level_on_its_last_move, .timeout = 600)
{
    FILE *file = fopen(TRAPS, "r");
    char line[2304];
    level_t trap;
    size_t count = 0;

    cr_assert_not_null(file, "cannot open %s", TRAPS);
    while (fgets(line, sizeof(line), file) != NULL) {
        if (line[0] == '#' || line[0] == '\n')
            continue;
        cr_assert_eq(sscanf(line, "%63[^\t]\t%2047[^\t]\t%63s", trap.file,
            trap.solution, trap.name), 3, "bad line in %s: %s", TRAPS, line);
        spring(&trap, loss_named(trap.name));
        count++;
    }
    fclose(file);
    cr_assert_geq(count, 14, "expected a trap for each level");
}

static void place(game_t *game, const unsigned int *key, size_t count)
{
    for (size_t s = 0; s < game->map->width * game->map->height; s++)
        game->boxes[s] = false;
    game->boxes_on_storage = 0;
    for (size_t i = 0; i < count; i++) {
        game->boxes[key[i]] = true;
        game->boxes_on_storage += game->map->tiles[key[i]] == TILE_STORAGE;
    }
    game->player = key[count];
}

static void assert_settled_reason(const analysis_t *analysis)
{
    char storage[256];
    text_buffer_t reason;

    buffer_init(&reason, storage, sizeof(storage));
    loss_describe(analysis, &reason);
    cr_assert_str_eq(storage, "No sequence of moves solves the level from"
        " here, checked ahead of time by an exhaustive search of this level.");
}

/* What one check cannot settle in its budget comes from bonus/settled.c, with its reason. */
static void judge_settled(const level_t *level, const settled_t *settled)
{
    map_t map;
    game_t game;
    analysis_t analysis;

    open_level(level, &map);
    cr_assert(game_init(&game, &map));
    cr_assert(analysis_init(&analysis, &map, ANALYSIS_BUDGET));
    cr_assert_eq(analysis.settled, settled, "%s", level->name);
    for (size_t i = 0; i < settled->count; i++) {
        place(&game, settled->keys + i * (settled->boxes + 1), settled->boxes);
        cr_assert_eq(analysis_check(&analysis, &game), settled->lost[i]
            ? VERDICT_LOST : VERDICT_SOLVABLE, "%s: entry %zu", level->name, i);
        cr_assert_eq(analysis.nodes, 0, "%s: entry %zu searched", level->name,
            i);
        if (settled->lost[i])
            assert_settled_reason(&analysis);
    }
    analysis_free(&analysis);
    game_free(&game);
    map_free(&map);
}

Test(levels, positions_settled_ahead_of_time_are_judged_from_the_table)
{
    static level_t levels[32];
    size_t count = read_index(levels, 32);
    map_t map;
    const settled_t *settled;
    size_t found = 0;

    for (size_t i = 0; i < count; i++) {
        open_level(&levels[i], &map);
        settled = settled_for(&map);
        map_free(&map);
        if (settled == NULL)
            continue;
        judge_settled(&levels[i], settled);
        found++;
    }
    cr_assert_eq(found, SETTLED_LEVELS, "a settled table matches no level");
}
