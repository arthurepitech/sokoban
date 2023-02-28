/*
** EPITECH PROJECT, 2023
** my_sokoban
** File description:
** Unit tests: when no box can be moved any more, the game is lost
*/

#include <stdlib.h>
#include <string.h>
#include "helpers.h"

static game_status_t status_after(const char *text, const char *moves)
{
    board_t b;
    game_status_t status;

    board_open(&b, text);
    play(&b, moves);
    status = game_status(&b.game);
    board_close(&b);
    return status;
}

Test(stuck, a_box_in_a_corner_cannot_move)
{
    cr_assert_eq(status_after("######\n#P X #\n#   O#\n######\n", "rr"),
        GAME_STUCK);
}

Test(stuck, a_box_along_a_wall_can_still_slide)
{
    cr_assert_eq(status_after("#######\n#  XP #\n#    O#\n#######\n", ""),
        GAME_PLAYING);
}

Test(stuck, boxes_block_each_other)
{
    cr_assert_eq(status_after("######\n#XX P#\n#  OO#\n######\n", ""),
        GAME_STUCK);
}

Test(stuck, a_box_the_player_cannot_reach_does_not_count)
{
    const char *text = "#######\n###P###\n# OX  #\n#######\n";

    cr_assert_eq(status_after(text, ""), GAME_STUCK);
}

/* One box held by three walls does not end the game while another can move. */
Test(stuck, one_box_against_three_walls_is_not_a_lost_game)
{
    const char *text = "#######\n##X####\n#P   O#\n# X  O#\n#######\n";

    cr_assert_eq(status_after(text, ""), GAME_PLAYING);
}

Test(stuck, the_player_may_walk_far_to_push)
{
    const char *text = "#########\n#P      #\n####### #\n#O  X   #\n#########\n";

    cr_assert_eq(status_after(text, ""), GAME_PLAYING);
}

Test(stuck, a_movable_box_on_storage_keeps_the_game_going)
{
    const char *text = "#######\n#X    #\n#  P  #\n#  XO #\n#   O #\n#######\n";

    cr_assert_eq(status_after(text, "ldr"), GAME_PLAYING);
}

Test(stuck, boxes_stuck_on_storage_count_like_the_others)
{
    const char *text = "#######\n#X PXO#\n#    O#\n#######\n";

    cr_assert_eq(status_after(text, ""), GAME_PLAYING);
    cr_assert_eq(status_after(text, "r"), GAME_STUCK);
}

Test(stuck, solved_wins_over_stuck)
{
    cr_assert_eq(status_after("#####\n#PXO#\n#####\n", "r"), GAME_SOLVED);
}

Test(stuck, a_map_can_be_lost_from_the_start)
{
    cr_assert_eq(status_after("#####\n#PO #\n##X##\n#####\n", ""), GAME_STUCK);
}

/*
** The oracle: from every square the player reaches with moves that do not
** push, try each direction with game_move itself. A push means a box can move.
*/
static bool can_push_by_trying(game_t *game)
{
    size_t squares = game->map->width * game->map->height;
    size_t start = game->player;
    bool *seen = calloc(squares, sizeof(bool));
    size_t *todo = malloc(squares * sizeof(size_t));
    bool *saved = malloc(squares * sizeof(bool));
    size_t count = 1;
    size_t saved_storage = game->boxes_on_storage;
    size_t saved_moves = game->moves;
    size_t saved_pushes = game->pushes;
    bool found = false;

    cr_assert(seen && todo && saved);
    memcpy(saved, game->boxes, squares * sizeof(bool));
    seen[start] = true;
    todo[0] = start;
    while (count > 0 && !found) {
        size_t from = todo[--count];
        for (int d = 0; d < 4 && !found; d++) {
            game->player = from;
            move_t move = game_move(game, (direction_t)d);
            found = move == MOVE_PUSHED;
            if (move == MOVE_WALKED && !seen[game->player]) {
                seen[game->player] = true;
                todo[count++] = game->player;
            }
        }
    }
    memcpy(game->boxes, saved, squares * sizeof(bool));
    game->player = start;
    game->boxes_on_storage = saved_storage;
    game->moves = saved_moves;
    game->pushes = saved_pushes;
    free(seen);
    free(todo);
    free(saved);
    return found;
}

static void check_invariants(const game_t *game)
{
    size_t squares = game->map->width * game->map->height;
    size_t boxes = 0;
    size_t stored = 0;

    for (size_t s = 0; s < squares; s++) {
        if (!game->boxes[s])
            continue;
        boxes++;
        stored += game->map->tiles[s] == TILE_STORAGE;
        cr_assert(game->map->tiles[s] == TILE_FLOOR
            || game->map->tiles[s] == TILE_STORAGE);
    }
    cr_assert_eq(boxes, game->map->box_count);
    cr_assert_eq(stored, game->boxes_on_storage);
    cr_assert_not(game->boxes[game->player]);
    cr_assert_neq(game->map->tiles[game->player], TILE_WALL);
}

Test(stuck, agrees_with_trying_every_move_on_random_maps)
{
    unsigned long long seed = 20231129;
    char text[160];
    board_t b;
    map_report_t report;

    for (int round = 0; round < 3000; round++) {
        do
            random_map(&seed, text);
        while (map_parse(&b.map, text, text_length(text), &report) != MAP_OK);
        cr_assert(game_init(&b.game, &b.map));
        for (int step = 0; step < 40; step++) {
            size_t moves = b.game.moves;
            move_t move = game_move(&b.game, (direction_t)next_random(&seed, 4));
            cr_assert_eq(b.game.moves, moves + (move != MOVE_BLOCKED));
            check_invariants(&b.game);
            cr_assert_eq(game_can_push(&b.game), can_push_by_trying(&b.game),
                "map:\n%s", text);
        }
        board_close(&b);
    }
}
