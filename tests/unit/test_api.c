/*
** EPITECH PROJECT, 2023
** my_sokoban
** File description:
** Unit tests: the functions the page calls, run natively
*/

#include "api.h"
#include "deadlock.h"
#include "helpers.h"
#include "play.h"

static const char *const LEVEL = "#######\n#P XO #\n# X  O#\n#######\n";

static void load(const char *text)
{
    cr_assert_eq(sokoban_load("level", text, text_length(text)), 0);
}

static void finish(void)
{
    sokoban_unload();
    curses_end();
}

TestSuite(api, .fini = finish);

static char shown(int y, int x)
{
    return (char)(sokoban_screen()[y * sokoban_cols() + x] & A_CHARTEXT);
}

Test(api, loads_and_draws_a_map)
{
    cr_assert(sokoban_resize(6, 9));
    load(LEVEL);
    cr_assert_eq(sokoban_width(), 7);
    cr_assert_eq(sokoban_height(), 4);
    cr_assert_eq(sokoban_boxes(), 2);
    cr_assert_eq(sokoban_stored(), 0);
    cr_assert(sokoban_fits());
    cr_assert_eq(shown(2, 2), 'P');
    cr_assert_eq(sokoban_ground(2, 2), TILE_FLOOR);
    cr_assert_eq(sokoban_ground(2, 5), TILE_STORAGE);
    cr_assert_eq(sokoban_ground(1, 1), TILE_WALL);
    cr_assert_eq(sokoban_ground(0, 0), TILE_OUTSIDE);
    cr_assert_eq(sokoban_ground(5, 8), TILE_OUTSIDE);
    cr_assert_eq(sokoban_ground(1, 0), TILE_OUTSIDE);
    cr_assert_eq(sokoban_lines(), 6);
    cr_assert_eq(sokoban_cols(), 9);
}

Test(api, refuses_a_map_with_the_message_of_the_binary)
{
    cr_assert_eq(sokoban_load("pasted map", "###\n#P#\n###\n", 12), 84);
    cr_assert_eq(sokoban_error(), MAP_NO_BOX);
    cr_assert_eq(sokoban_error_line(), 0);
    cr_assert_str_eq(sokoban_message(),
        "my_sokoban_bonus: pasted map: no box 'X' on the map\n");
    cr_assert_eq(sokoban_status(), GAME_PLAYING);
    cr_assert_eq(sokoban_exit_status(), -1);
    cr_assert_eq(sokoban_key(KEY_RIGHT), PLAY_NOTHING);
    cr_assert_eq(sokoban_moves(), 0);
    cr_assert_eq(sokoban_undo(), 0);
    cr_assert_eq(sokoban_ground(0, 0), TILE_OUTSIDE);
}

Test(api, plays_until_solved_then_refuses_moves)
{
    cr_assert(sokoban_resize(4, 7));
    load(LEVEL);
    cr_assert_eq(sokoban_key(KEY_RIGHT), PLAY_WALKED);
    cr_assert_eq(sokoban_key(KEY_RIGHT), PLAY_PUSHED);
    cr_assert_eq(sokoban_key('q'), PLAY_NOTHING);
    cr_assert_eq(sokoban_key(ERR), PLAY_NOTHING);
    sokoban_key(KEY_LEFT);
    sokoban_key(KEY_LEFT);
    sokoban_key(KEY_DOWN);
    sokoban_key(KEY_RIGHT);
    sokoban_key(KEY_RIGHT);
    cr_assert_eq(sokoban_exit_status(), -1);
    cr_assert_eq(sokoban_key(KEY_RIGHT), PLAY_PUSHED);
    cr_assert_eq(sokoban_status(), GAME_SOLVED);
    cr_assert_eq(sokoban_exit_status(), 0);
    cr_assert_eq(sokoban_moves(), 8);
    cr_assert_eq(sokoban_pushes(), 4);
    cr_assert_eq(sokoban_key(KEY_LEFT), PLAY_NOTHING);
    cr_assert(sokoban_undo());
    cr_assert_eq(sokoban_status(), GAME_PLAYING);
    cr_assert_eq(sokoban_moves(), 7);
    cr_assert_eq(sokoban_key(' '), PLAY_RESET);
    cr_assert_eq(sokoban_moves(), 0);
    cr_assert_not(sokoban_can_undo());
}

/* The box starts against a wall with no storage along it: lost before the first key. */
Test(api, a_map_lost_from_the_start_exits_with_one_at_once)
{
    cr_assert(sokoban_resize(4, 6));
    load("######\n#P X #\n#   O#\n######\n");
    cr_assert_eq(sokoban_status(), GAME_STUCK);
    cr_assert_eq(sokoban_exit_status(), 1);
    cr_assert_eq(sokoban_loss(), LOSS_WALL);
    cr_assert_eq(sokoban_key(KEY_RIGHT), PLAY_NOTHING);
    cr_assert_not(sokoban_can_undo());
    cr_assert_eq(sokoban_key(' '), PLAY_RESET);
    cr_assert_eq(sokoban_exit_status(), 1);
}

Test(api, a_small_screen_hides_the_map_and_holds_the_keys)
{
    cr_assert(sokoban_resize(4, 7));
    load(LEVEL);
    sokoban_key(KEY_RIGHT);
    cr_assert(sokoban_resize(3, 7));
    cr_assert_not(sokoban_fits());
    cr_assert_eq(shown(0, 0), 'P');
    cr_assert_eq(shown(0, 1), 'l');
    cr_assert_eq(sokoban_key(KEY_RIGHT), PLAY_NOTHING);
    cr_assert_eq(sokoban_undo(), 0);
    cr_assert(sokoban_resize(4, 7));
    cr_assert_eq(shown(1, 2), 'P');
    cr_assert(sokoban_undo());
    cr_assert_eq(shown(1, 1), 'P');
}

Test(api, checking_a_map_leaves_the_game_in_play)
{
    cr_assert(sokoban_resize(4, 7));
    load(LEVEL);
    sokoban_key(KEY_RIGHT);
    cr_assert_eq(sokoban_check("your_map", "###\n#P#\n###\n", 12), 84);
    cr_assert_str_eq(sokoban_message(),
        "my_sokoban_bonus: your_map: no box 'X' on the map\n");
    cr_assert_eq(sokoban_check("your_map", "#####\n#PXO \n#####", 17), 84);
    cr_assert_eq(sokoban_error(), MAP_NOT_CLOSED);
    cr_assert_eq(sokoban_error_line(), 2);
    cr_assert_eq(sokoban_error_column(), 5);
    cr_assert_eq(sokoban_check("your_map", "#####\n#PXO#\n#####", 17), 0);
    cr_assert_eq(sokoban_moves(), 1);
    cr_assert_eq(sokoban_width(), 7);
}

Test(api, loading_again_replaces_the_game)
{
    cr_assert(sokoban_resize(4, 7));
    load(LEVEL);
    sokoban_key(KEY_RIGHT);
    load("#####\n#PXO#\n#####\n");
    cr_assert_eq(sokoban_moves(), 0);
    cr_assert_eq(sokoban_width(), 5);
    sokoban_unload();
    cr_assert_eq(sokoban_width(), 0);
    cr_assert_eq(sokoban_boxes(), 0);
    cr_assert_eq(sokoban_stored(), 0);
    cr_assert_eq(sokoban_pushes(), 0);
    cr_assert_eq(sokoban_height(), 0);
    cr_assert_not(sokoban_can_undo());
}

/* The page runs the bonus build: a hopeless push ends the game, with its reason and marks. */
Test(api, a_proven_loss_ends_the_game_with_its_reason)
{
    cr_assert(sokoban_resize(5, 7));
    load("#######\n#     #\n# X   #\n# P  O#\n#######\n");
    cr_assert_eq(sokoban_loss(), LOSS_NONE);
    cr_assert_str_eq(sokoban_reason(), "");
    cr_assert_gt(sokoban_nodes(), 0, "the first check searches for a solution");
    cr_assert_eq(sokoban_key(KEY_UP), PLAY_PUSHED);
    cr_assert_eq(sokoban_status(), GAME_STUCK);
    cr_assert_eq(sokoban_exit_status(), 1);
    cr_assert_eq(sokoban_loss(), LOSS_WALL);
    cr_assert_str_eq(sokoban_reason(), "This box is against a wall with no"
        " storage along it: it can never reach one.");
    cr_assert_eq(sokoban_mark(1, 2), MARK_BOX);
    cr_assert_eq(sokoban_mark(1, 5), MARK_SQUARE);
    cr_assert_eq(sokoban_mark(2, 2), 0);
    cr_assert_eq(sokoban_mark(-1, 0), 0);
    cr_assert_eq(sokoban_key(KEY_RIGHT), PLAY_NOTHING);
    cr_assert_eq(sokoban_undo(), 1);
    cr_assert_eq(sokoban_status(), GAME_PLAYING);
    cr_assert_eq(sokoban_loss(), LOSS_NONE);
    cr_assert_eq(sokoban_mark(1, 2), 0);
}

Test(api, nothing_is_lost_before_a_map_is_loaded)
{
    cr_assert_eq(sokoban_loss(), LOSS_NONE);
    cr_assert_str_eq(sokoban_reason(), "");
    cr_assert_eq(sokoban_mark(0, 0), 0);
    cr_assert_eq(sokoban_nodes(), 0);
}
