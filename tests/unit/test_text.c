/*
** EPITECH PROJECT, 2023
** my_sokoban
** File description:
** Unit tests: strings, numbers, output
*/

#include <criterion/criterion.h>
#include <criterion/redirect.h>
#include <signal.h>
#include <stdint.h>
#include <unistd.h>
#include "text.h"

Test(text, length_and_equality)
{
    cr_assert_eq(text_length(""), 0);
    cr_assert_eq(text_length("my_sokoban"), 10);
    cr_assert(text_equal("-h", "-h"));
    cr_assert(text_equal("", ""));
    cr_assert_not(text_equal("-h", "-hh"));
    cr_assert_not(text_equal("-hh", "-h"));
    cr_assert_not(text_equal("-h", ""));
    cr_assert_not(text_equal("a", "b"));
}

Test(text, numbers)
{
    char storage[32];
    text_buffer_t buffer;

    buffer_init(&buffer, storage, sizeof(storage));
    buffer_add_number(&buffer, 0);
    buffer_add_char(&buffer, ' ');
    buffer_add_number(&buffer, 1007);
    buffer_add_char(&buffer, ' ');
    buffer_add_number(&buffer, SIZE_MAX);
    cr_assert_str_eq(storage, "0 1007 18446744073709551615");
}

Test(text, truncates_instead_of_overflowing)
{
    char storage[8] = "XXXXXXX";
    text_buffer_t buffer;

    buffer_init(&buffer, storage, 6);
    buffer_add(&buffer, "warehouse");
    cr_assert_str_eq(storage, "wareh");
    cr_assert_eq(buffer.length, 5);
    cr_assert_eq(storage[6], 'X');
    buffer_add_char(&buffer, '!');
    cr_assert_str_eq(storage, "wareh");
}

Test(text, empty_capacity_writes_nothing)
{
    char storage[1] = { 'X' };
    text_buffer_t buffer;

    buffer_init(&buffer, storage, 0);
    buffer_add(&buffer, "box");
    cr_assert_eq(storage[0], 'X');
    cr_assert_eq(buffer.length, 0);
}

Test(text, writes_everything, .init = cr_redirect_stdout)
{
    cr_assert(write_text(1, "#PXO#\n"));
    cr_assert(write_all(1, "ab", 0));
    fflush(stdout);
    cr_assert_stdout_eq_str("#PXO#\n");
}

Test(text, reports_a_failed_write)
{
    int fds[2];

    cr_assert_eq(pipe(fds), 0);
    close(fds[0]);
    signal(SIGPIPE, SIG_IGN);
    cr_assert_not(write_text(fds[1], "lost"));
    close(fds[1]);
}
