/*
** EPITECH PROJECT, 2023
** my_sokoban
** File description:
** Unit tests: every allocation that fails is reported, and nothing leaks
*/

#include <curses.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include "api.h"
#include "fail_malloc.h"
#include "helpers.h"
#include "deadlock.h"
#include "loader.h"
#include "terminal.h"
#include "undo.h"

static const char LEVEL[] = "#######\n#P XO #\n#######\n";

Test(memory, a_map_without_memory)
{
    map_t map;
    map_report_t report;
    char storage[128];
    text_buffer_t message;

    for (int successes = 0; successes < 4; successes++) {
        fail_malloc_after(successes);
        cr_assert_eq(map_parse(&map, LEVEL, sizeof(LEVEL) - 1, &report),
            MAP_NO_MEMORY, "allocation %d", successes + 1);
        cr_assert_null(map.tiles);
        cr_assert_null(map.boxes);
    }
    buffer_init(&message, storage, sizeof(storage));
    map_describe(&report, &message);
    cr_assert_str_eq(storage, "not enough memory for a map of 7 columns by "
        "3 lines");
}

Test(memory, a_game_without_memory)
{
    board_t b;

    board_open(&b, LEVEL);
    game_free(&b.game);
    for (int successes = 0; successes < 3; successes++) {
        fail_malloc_after(successes);
        cr_assert_not(game_init(&b.game, &b.map));
        cr_assert_null(b.game.boxes);
        cr_assert_null(b.game.queue);
        cr_assert_null(b.game.reached);
    }
    map_free(&b.map);
}

/* Each allocation of the analysis in turn fails: none is kept, none is leaked. */
Test(memory, an_analysis_without_memory)
{
    board_t b;
    analysis_t analysis;
    int successes = 0;

    board_open(&b, LEVEL);
    for (; successes < 64; successes++) {
        fail_malloc_after(successes);
        if (analysis_init(&analysis, &b.map, ANALYSIS_BUDGET))
            break;
    }
    fail_malloc_after(-1);
    cr_assert_gt(successes, 20, "the analysis allocates its tables once");
    cr_assert_lt(successes, 64);
    cr_assert_eq(analysis_check(&analysis, &b.game), VERDICT_SOLVABLE);
    analysis_free(&analysis);
    board_close(&b);
}

Test(memory, the_page_without_memory_for_the_analysis, .fini = curses_end)
{
    cr_assert(sokoban_resize(3, 7));
    fail_malloc_after(4 + 3);
    cr_assert_eq(sokoban_load("level", LEVEL, sizeof(LEVEL) - 1), 84);
    cr_assert_str_eq(sokoban_message(),
        "my_sokoban_bonus: not enough memory to start the game\n");
    cr_assert_eq(sokoban_status(), GAME_PLAYING);
}

Test(memory, undo_without_memory_is_given_up, .fini = curses_end)
{
    history_t history;

    history_init(&history);
    fail_malloc_after(0);
    cr_assert_not(history_record(&history, DIRECTION_UP));
    cr_assert_eq(history.count, 0);
    cr_assert(sokoban_resize(3, 7));
    cr_assert_eq(sokoban_load("level", LEVEL, sizeof(LEVEL) - 1), 0);
    fail_malloc_after(0);
    cr_assert_eq(sokoban_key(KEY_RIGHT), 2);
    cr_assert_not(sokoban_can_undo());
    cr_assert_eq(sokoban_undo(), 0);
    cr_assert_eq(sokoban_key(' '), 4);
    cr_assert_eq(sokoban_key(KEY_RIGHT), 2);
    cr_assert(sokoban_can_undo());
    sokoban_unload();
}

Test(memory, the_page_without_memory, .fini = curses_end)
{
    fail_malloc_after(4);
    cr_assert_eq(sokoban_load("level", LEVEL, sizeof(LEVEL) - 1), 84);
    cr_assert_str_eq(sokoban_message(),
        "my_sokoban_bonus: not enough memory to start the game\n");
    cr_assert_eq(sokoban_width(), 0);
    for (int successes = 0; successes < 2; successes++) {
        fail_malloc_after(successes);
        cr_assert_not(curses_resize(4, 4));
    }
    cr_assert_eq(sokoban_resize(4, 4), 1);
    fail_malloc_after(0);
    cr_assert_eq(sokoban_resize(5, 5), 0);
}

Test(memory, a_file_without_memory)
{
    char *text;
    size_t length;
    char path[] = "/tmp/my_sokoban_memory_XXXXXX";
    int fd = mkstemp(path);

    cr_assert_geq(fd, 0);
    cr_assert_eq(write(fd, LEVEL, sizeof(LEVEL) - 1), (ssize_t)sizeof(LEVEL) - 1);
    close(fd);
    fail_malloc_after(0);
    cr_assert_eq(load_file(path, &text, &length), LOAD_NO_MEMORY);
    cr_assert_null(text);
    unlink(path);
}

Test(memory, the_last_turn_without_memory)
{
    board_t b;

    board_open(&b, LEVEL);
    fail_malloc_after(0);
    cr_assert_not(print_last_turn(&b.game));
    board_close(&b);
}
