/*
** EPITECH PROJECT, 2023
** my_sokoban
** File description:
** Unit tests: the last turn and the error messages
*/

#include "helpers.h"
#include <criterion/redirect.h>
#include "errors.h"
#include "terminal.h"

Test(last_turn, prints_the_board_as_the_last_move_left_it_and_only_it,
    .init = cr_redirect_stdout)
{
    board_t b;

    board_open(&b, "   \n  ######  \n  #P XO#\n  # O X#\n  ######\n\n   ##");
    play(&b, "rr");
    cr_assert(print_last_turn(&b.game));
    fflush(stdout);
    cr_assert_stdout_eq_str("######\n#  PX#\n# O X#\n######\n");
    board_close(&b);
}

Test(errors, name_the_program_and_the_file, .init = cr_redirect_stderr)
{
    error_write("my_sokoban", "maps/a", "the map is empty");
    error_write("my_sokoban_bonus", NULL, "one map file expected");
    fflush(stderr);
    cr_assert_stderr_eq_str("my_sokoban: maps/a: the map is empty\n"
        "my_sokoban_bonus: one map file expected\n");
}

Test(errors, the_page_gets_the_same_text)
{
    char storage[128];
    text_buffer_t buffer;

    buffer_init(&buffer, storage, sizeof(storage));
    error_format(&buffer, "my_sokoban", "maps/a", "the map is empty");
    cr_assert_str_eq(storage, "my_sokoban: maps/a: the map is empty\n");
    buffer_init(&buffer, storage, sizeof(storage));
    error_format(&buffer, "my_sokoban_bonus", NULL, "not enough memory");
    cr_assert_str_eq(storage, "my_sokoban_bonus: not enough memory\n");
}
