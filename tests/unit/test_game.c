/*
** EPITECH PROJECT, 2023
** my_sokoban
** File description:
** Unit tests: moves, pushes, storage shown again, reset, the win
*/

#include "helpers.h"

static void expect_board(const board_t *board, const char *expected)
{
    char shown[512];

    board_text(board, shown, sizeof(shown));
    cr_assert_str_eq(shown, expected);
}

Test(game, walks_onto_floor_and_storage)
{
    board_t b;

    board_open(&b, "######\n#P  O#\n#X  O#\n#   X#\n######\n");
    cr_assert_eq(game_move(&b.game, DIRECTION_RIGHT), MOVE_WALKED);
    cr_assert_eq(game_move(&b.game, DIRECTION_RIGHT), MOVE_WALKED);
    cr_assert_eq(game_move(&b.game, DIRECTION_RIGHT), MOVE_WALKED);
    expect_board(&b, "######\n#   P#\n#X  O#\n#   X#\n######\n");
    cr_assert_eq(b.game.moves, 3);
    cr_assert_eq(b.game.pushes, 0);
    board_close(&b);
}

Test(game, storage_shows_again_when_the_player_leaves)
{
    board_t b;

    board_open(&b, "######\n#P O #\n#X  O#\n#   X#\n######\n");
    play(&b, "rrr");
    expect_board(&b, "######\n#  OP#\n#X  O#\n#   X#\n######\n");
    board_close(&b);
}

Test(game, walls_stop_the_player)
{
    board_t b;

    board_open(&b, "#####\n#P  #\n#XO #\n#####\n");
    cr_assert_eq(game_move(&b.game, DIRECTION_UP), MOVE_BLOCKED);
    cr_assert_eq(game_move(&b.game, DIRECTION_LEFT), MOVE_BLOCKED);
    cr_assert_eq(b.game.player, at(&b, 1, 1));
    cr_assert_eq(b.game.moves, 0);
    board_close(&b);
}

Test(game, a_step_never_leaves_the_grid)
{
    board_t b;
    size_t next = 99;

    board_open(&b, "#####\n#PXO#\n#####\n");
    cr_assert_not(game_step(&b.map, at(&b, 0, 1), DIRECTION_LEFT, &next));
    cr_assert_not(game_step(&b.map, at(&b, 4, 1), DIRECTION_RIGHT, &next));
    cr_assert_not(game_step(&b.map, at(&b, 2, 0), DIRECTION_UP, &next));
    cr_assert_not(game_step(&b.map, at(&b, 2, 2), DIRECTION_DOWN, &next));
    cr_assert_eq(next, 99);
    cr_assert(game_step(&b.map, at(&b, 2, 1), DIRECTION_DOWN, &next));
    cr_assert_eq(next, at(&b, 2, 2));
    board_close(&b);
}

Test(game, ragged_lines_play_like_any_map)
{
    board_t b;

    board_open(&b, "  ####\n###  #\n#P X O#\n#######\n\n");
    cr_assert_eq(play(&b, "rrr"), 2);
    cr_assert_eq(game_status(&b.game), GAME_SOLVED);
    board_close(&b);
}

Test(game, pushes_a_box_onto_storage_and_off_again)
{
    board_t b;

    board_open(&b, "#######\n#P XO #\n#######\n");
    cr_assert_eq(game_move(&b.game, DIRECTION_RIGHT), MOVE_WALKED);
    cr_assert_eq(game_move(&b.game, DIRECTION_RIGHT), MOVE_PUSHED);
    cr_assert_eq(b.game.boxes_on_storage, 1);
    expect_board(&b, "#######\n#  PX #\n#######\n");
    cr_assert_eq(game_move(&b.game, DIRECTION_RIGHT), MOVE_PUSHED);
    cr_assert_eq(b.game.boxes_on_storage, 0);
    expect_board(&b, "#######\n#   PX#\n#######\n");
    cr_assert_eq(b.game.pushes, 2);
    cr_assert_eq(b.game.moves, 3);
    board_close(&b);
}

Test(game, boxes_stop_at_walls_and_boxes)
{
    board_t b;

    board_open(&b, "#######\n#PXXOO#\n#X    #\n##O   #\n#######\n");
    cr_assert_eq(game_move(&b.game, DIRECTION_RIGHT), MOVE_BLOCKED);
    cr_assert_eq(game_move(&b.game, DIRECTION_DOWN), MOVE_BLOCKED);
    cr_assert_eq(b.game.pushes, 0);
    board_close(&b);
    board_open(&b, "########\n#PX XOO#\n########\n");
    play(&b, "r");
    cr_assert_eq(game_move(&b.game, DIRECTION_RIGHT), MOVE_BLOCKED);
    board_close(&b);
}

Test(game, a_box_cannot_be_pulled)
{
    board_t b;

    board_open(&b, "#######\n# XP O#\n#######\n");
    cr_assert_eq(game_move(&b.game, DIRECTION_RIGHT), MOVE_WALKED);
    expect_board(&b, "#######\n# X PO#\n#######\n");
    board_close(&b);
}

Test(game, reset_puts_everything_back)
{
    board_t b;

    board_open(&b, "#######\n#P XO #\n#  XO #\n#######\n");
    play(&b, "rrdl");
    cr_assert_eq(b.game.boxes_on_storage, 1);
    game_reset(&b.game);
    expect_board(&b, "#######\n#P XO #\n#  XO #\n#######\n");
    cr_assert_eq(b.game.moves, 0);
    cr_assert_eq(b.game.pushes, 0);
    cr_assert_eq(b.game.boxes_on_storage, 0);
    board_close(&b);
}

Test(game, solved_when_every_box_is_on_storage)
{
    board_t b;

    board_open(&b, "#######\n#P XO #\n# X  O#\n#######\n");
    play(&b, "rr");
    cr_assert_eq(game_status(&b.game), GAME_PLAYING);
    play(&b, "lldrrr");
    cr_assert_eq(b.game.boxes_on_storage, 2);
    cr_assert_eq(game_status(&b.game), GAME_SOLVED);
    cr_assert_eq(game_exit_status(GAME_SOLVED), 0);
    cr_assert_eq(game_exit_status(GAME_STUCK), 1);
    cr_assert_eq(game_exit_status(GAME_PLAYING), 1);
    board_close(&b);
}

Test(game, spare_storage_locations_may_stay_empty)
{
    board_t b;

    board_open(&b, "#######\n#PXO O#\n#######\n");
    play(&b, "r");
    cr_assert_eq(game_status(&b.game), GAME_SOLVED);
    board_close(&b);
}

Test(game, squares_say_what_is_under_them)
{
    board_t b;
    bool on_storage;

    board_open(&b, "#####\n#PXO#\n#####\n");
    cr_assert_eq(game_square(&b.game, at(&b, 0, 0), &on_storage), '#');
    cr_assert_not(on_storage);
    cr_assert_eq(game_square(&b.game, at(&b, 3, 1), &on_storage), 'O');
    cr_assert(on_storage);
    play(&b, "r");
    cr_assert_eq(game_square(&b.game, at(&b, 3, 1), &on_storage), 'X');
    cr_assert(on_storage);
    cr_assert_eq(game_square(&b.game, at(&b, 2, 1), &on_storage), 'P');
    cr_assert_not(on_storage);
    cr_assert_eq(game_square(&b.game, at(&b, 1, 1), &on_storage), ' ');
    board_close(&b);
}
