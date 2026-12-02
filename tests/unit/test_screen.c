/*
** EPITECH PROJECT, 2023
** my_sokoban
** File description:
** Unit tests: what the screen shows, and what each key does; drawn with the
** in-memory curses of the page, so that the screen can be read back
*/

#include <curses.h>
#include "helpers.h"
#include "play.h"
#include "screen.h"

static const char *const SMALL = "#####\n#PXO#\n#####\n";

static void row(int y, char *out)
{
    const chtype *screen = curses_screen();

    for (int x = 0; x < COLS; x++)
        out[x] = (char)(screen[y * COLS + x] & A_CHARTEXT);
    out[COLS] = '\0';
}

static void expect_row(int y, const char *expected)
{
    char shown[256];

    row(y, shown);
    cr_assert_str_eq(shown, expected, "line %d", y);
}

static chtype cell(int y, int x)
{
    return curses_screen()[y * COLS + x];
}

static void teardown(void)
{
    curses_end();
}

TestSuite(screen, .fini = teardown);

Test(screen, centres_the_map)
{
    board_t b;

    board_open(&b, SMALL);
    cr_assert(curses_resize(7, 11));
    screen_draw(&b.game);
    expect_row(1, "           ");
    expect_row(2, "   #####   ");
    expect_row(3, "   #PXO#   ");
    expect_row(4, "   #####   ");
    expect_row(5, "           ");
    board_close(&b);
}

Test(screen, an_exact_fit_is_enough)
{
    board_t b;

    board_open(&b, SMALL);
    cr_assert(curses_resize(3, 5));
    cr_assert(screen_fits(&b.map));
    screen_draw(&b.game);
    expect_row(0, "#####");
    expect_row(1, "#PXO#");
    expect_row(2, "#####");
    board_close(&b);
}

Test(screen, bold_marks_what_stands_on_storage)
{
    board_t b;

    board_open(&b, "######\n#PXO #\n#  O #\n# X  #\n######\n");
    cr_assert(curses_resize(5, 6));
    play(&b, "r");
    screen_draw(&b.game);
    cr_assert_eq(cell(1, 3), (chtype)'X' | A_BOLD);
    cr_assert_eq(cell(1, 2), (chtype)'P');
    cr_assert_eq(cell(2, 3), (chtype)'O');
    play(&b, "dr");
    screen_draw(&b.game);
    cr_assert_eq(cell(2, 3), (chtype)'P' | A_BOLD);
    board_close(&b);
}

/* TEXT in the middle of a line of WIDTH columns, as the message centres it. */
static void centred(const char *text, int width, char *out)
{
    int length = (int)text_length(text);
    int left = (width - length) / 2;

    for (int x = 0; x < width; x++)
        out[x] = x >= left && x < left + length ? text[x - left] : ' ';
    out[width] = '\0';
}

static void expect_centred(int y, const char *text)
{
    char expected[256];

    centred(text, COLS, expected);
    expect_row(y, expected);
}

Test(screen, asks_to_enlarge_the_terminal_in_the_middle)
{
    board_t b;

    board_open(&b, "#####################\n#P X O              #\n"
        "#####################\n");
    cr_assert(curses_resize(3, 21));
    cr_assert(screen_fits(&b.map));
    cr_assert(curses_resize(2, 21));
    cr_assert_not(screen_fits(&b.map));
    cr_assert(curses_resize(6, 20));
    cr_assert_not(screen_fits(&b.map));
    screen_draw(&b.game);
    expect_centred(0, "Please enlarge the");
    expect_centred(1, "terminal to see the");
    expect_centred(2, "whole map.");
    expect_centred(3, "The map needs 21");
    expect_centred(4, "columns and 3 lines.");
    expect_centred(5, "");
    board_close(&b);
}

Test(screen, draws_only_the_view_of_a_messy_map)
{
    board_t b;

    board_open(&b, "            \n   #####   ##\n   #PXO#\n   #####  ####\n\n  ##\n");
    cr_assert(curses_resize(5, 9));
    screen_draw(&b.game);
    expect_row(0, "         ");
    expect_row(1, "  #####  ");
    expect_row(2, "  #PXO#  ");
    expect_row(3, "  #####  ");
    cr_assert(curses_resize(2, 60));
    screen_draw(&b.game);
    expect_centred(1, "The map needs 5 columns and 3 lines.");
    board_close(&b);
}

Test(screen, cuts_words_longer_than_the_terminal)
{
    board_t b;

    board_open(&b, SMALL);
    cr_assert(curses_resize(2, 1));
    screen_draw(&b.game);
    expect_row(0, "P");
    expect_row(1, "l");
    board_close(&b);
}

Test(screen, nothing_to_draw_on_a_screen_of_no_size)
{
    board_t b;

    board_open(&b, SMALL);
    cr_assert(curses_resize(0, 0));
    cr_assert_not(screen_fits(&b.map));
    screen_draw(&b.game);
    cr_assert_eq(LINES, 0);
    board_close(&b);
}

Test(curses, draws_only_what_refresh_sent)
{
    cr_assert(curses_resize(2, 3));
    cr_assert_eq(mvaddch(0, 0, 'X'), OK);
    cr_assert_eq(cell(0, 0), (chtype)' ');
    refresh();
    cr_assert_eq(cell(0, 0), (chtype)'X');
    cr_assert_eq(mvaddch(2, 0, 'X'), ERR);
    cr_assert_eq(mvaddch(0, -1, 'X'), ERR);
    cr_assert_eq(move(1, 2), OK);
    cr_assert_eq(move(1, 3), ERR);
    cr_assert_eq(mvaddnstr(1, 1, "abc", -1), ERR);
    cr_assert_eq(mvaddnstr(1, 0, "abc", 2), OK);
    cr_assert_eq(mvaddnstr(5, 0, "abc", 2), ERR);
    refresh();
    expect_row(1, "abb");
    erase();
    refresh();
    expect_row(1, "   ");
}

Test(play, arrows_move_and_redraw)
{
    board_t b;
    direction_t direction;
    unsigned int refreshes;

    board_open(&b, "######\n#P XO#\n######\n");
    cr_assert(curses_resize(3, 6));
    refreshes = curses_refreshes();
    cr_assert_eq(play_key(&b.game, KEY_RIGHT), PLAY_WALKED);
    cr_assert_eq(curses_refreshes(), refreshes + 1);
    cr_assert_eq(play_key(&b.game, KEY_RIGHT), PLAY_PUSHED);
    cr_assert_eq(play_key(&b.game, KEY_UP), PLAY_BLOCKED);
    cr_assert_eq(play_key(&b.game, KEY_DOWN), PLAY_BLOCKED);
    cr_assert_eq(play_key(&b.game, KEY_LEFT), PLAY_WALKED);
    expect_row(1, "# P X#");
    cr_assert(play_direction(KEY_UP, &direction));
    cr_assert_eq(direction, DIRECTION_UP);
    cr_assert_not(play_direction('w', &direction));
    board_close(&b);
}

Test(play, space_resets_q_quits_other_keys_do_nothing)
{
    board_t b;
    unsigned int refreshes;

    board_open(&b, "######\n#P XO#\n######\n");
    cr_assert(curses_resize(3, 6));
    play_key(&b.game, KEY_RIGHT);
    cr_assert_eq(play_key(&b.game, ' '), PLAY_RESET);
    cr_assert_eq(b.game.moves, 0);
    expect_row(1, "#P XO#");
    refreshes = curses_refreshes();
    cr_assert_eq(play_key(&b.game, 'a'), PLAY_NOTHING);
    cr_assert_eq(play_key(&b.game, '\n'), PLAY_NOTHING);
    cr_assert_eq(curses_refreshes(), refreshes);
    cr_assert_eq(play_key(&b.game, KEY_RESIZE), PLAY_REDRAWN);
    cr_assert_eq(curses_refreshes(), refreshes + 1);
    cr_assert_eq(play_key(&b.game, 'q'), PLAY_QUIT);
    cr_assert_eq(play_key(&b.game, ERR), PLAY_QUIT);
    board_close(&b);
}

Test(play, keys_wait_while_the_map_is_hidden)
{
    board_t b;

    board_open(&b, "######\n#P XO#\n######\n");
    cr_assert(curses_resize(3, 6));
    play_key(&b.game, KEY_RIGHT);
    cr_assert(curses_resize(2, 6));
    cr_assert_eq(play_key(&b.game, KEY_RESIZE), PLAY_REDRAWN);
    cr_assert_eq(play_key(&b.game, KEY_RIGHT), PLAY_NOTHING);
    cr_assert_eq(play_key(&b.game, ' '), PLAY_NOTHING);
    cr_assert_eq(b.game.moves, 1);
    cr_assert(curses_resize(3, 6));
    cr_assert_eq(play_key(&b.game, KEY_RIGHT), PLAY_PUSHED);
    board_close(&b);
}
