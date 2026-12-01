/*
** EPITECH PROJECT, 2023
** my_sokoban
** File description:
** Unit tests (bonus): undo, by replaying all moves but the last
*/

#include "helpers.h"
#include "undo.h"

Test(undo, goes_back_one_move_at_a_time)
{
    board_t b;
    history_t history;

    board_open(&b, "#######\n#P XO #\n#######\n");
    history_init(&history);
    cr_assert_not(history_undo(&history, &b.game));
    game_move(&b.game, DIRECTION_RIGHT);
    cr_assert(history_record(&history, DIRECTION_RIGHT));
    game_move(&b.game, DIRECTION_RIGHT);
    cr_assert(history_record(&history, DIRECTION_RIGHT));
    cr_assert_eq(b.game.boxes_on_storage, 1);
    cr_assert(history_undo(&history, &b.game));
    cr_assert_eq(b.game.boxes_on_storage, 0);
    cr_assert(b.game.boxes[at(&b, 3, 1)]);
    cr_assert_eq(b.game.player, at(&b, 2, 1));
    cr_assert_eq(b.game.moves, 1);
    cr_assert_eq(b.game.pushes, 0);
    cr_assert(history_undo(&history, &b.game));
    cr_assert_eq(b.game.player, at(&b, 1, 1));
    cr_assert_not(history_undo(&history, &b.game));
    history_free(&history);
    board_close(&b);
}

Test(undo, keeps_long_games)
{
    board_t b;
    history_t history;

    board_open(&b, "#######\n#P XO #\n#######\n");
    history_init(&history);
    for (int i = 0; i < 500; i++) {
        direction_t d = i % 2 == 0 ? DIRECTION_DOWN : DIRECTION_UP;
        cr_assert(history_record(&history, d));
    }
    cr_assert_eq(history.count, 500);
    cr_assert_geq(history.capacity, 500);
    cr_assert(history_undo(&history, &b.game));
    cr_assert_eq(history.count, 499);
    history_clear(&history);
    cr_assert_eq(history.count, 0);
    history_free(&history);
    cr_assert_null(history.moves);
    board_close(&b);
}
