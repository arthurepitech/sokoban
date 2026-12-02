/*
** EPITECH PROJECT, 2023
** my_sokoban
** File description:
** Unit tests: the program around the game, when memory runs out or a
** message cannot be written. The terminal is played by the test itself: the
** unit tests do not link the ncurses front end, this file stands for it.
*/

#include <stdio.h>
#include <string.h>
#include "helpers.h"
#include <criterion/redirect.h>
#include "fail_malloc.h"
#include "referee.h"
#include "terminal.h"

static const char MAP[] = "tests/fixtures/maps/valid/corridor.txt";

/* How the terminal of these tests plays: whether it starts, how the game ends, then. */
static struct {
    bool starts;
    game_status_t end;
    int successes_after;
} terminal = { true, GAME_SOLVED, -1 };

bool terminal_play(game_t *game, const referee_t *referee, game_status_t *end)
{
    (void)game;
    (void)referee;
    if (!terminal.starts)
        return false;
    *end = terminal.end;
    if (terminal.successes_after >= 0)
        fail_malloc_after(terminal.successes_after);
    return true;
}

static game_status_t rule(void *data, game_t *game)
{
    (void)data;
    return game_status(game);
}

static bool refuse(void *data, const map_t *map)
{
    (void)data;
    (void)map;
    return false;
}

static bool silent(void *data)
{
    (void)data;
    return false;
}

static int run_program(const referee_t *referee)
{
    char *argv[] = { "my_sokoban", (char *)MAP, NULL };

    return program_run(2, argv, referee);
}

/* What the program wrote on the error output, read back. */
static void errors(char *out, size_t size)
{
    FILE *stream = cr_get_redirected_stderr();
    size_t length;

    fflush(stderr);
    length = fread(out, 1, size - 1, stream);
    out[length] = '\0';
}

Test(program, every_allocation_that_fails_ends_with_84,
    .init = cr_redirect_stderr)
{
    referee_t referee = { .name = "my_sokoban", .judge = rule };
    char messages[4096];
    int status = 84;
    int successes = 0;

    for (; status == 84 && successes < 32; successes++) {
        fail_malloc_after(successes);
        status = run_program(&referee);
    }
    fail_malloc_after(-1);
    cr_assert_eq(status, 0, "the game never started");
    cr_assert_gt(successes, 3);
    errors(messages, sizeof(messages));
    cr_assert_not_null(strstr(messages,
        "my_sokoban: not enough memory to start the game\n"), "%s", messages);
    cr_assert_not_null(strstr(messages, "my_sokoban: " "tests/fixtures/maps/"
        "valid/corridor.txt: not enough memory"), "%s", messages);
}

Test(program, a_referee_that_cannot_start_ends_with_84,
    .init = cr_redirect_stderr)
{
    referee_t referee = { .name = "my_sokoban_bonus", .judge = rule,
        .start = refuse };

    cr_assert_eq(run_program(&referee), 84);
    fflush(stderr);
    cr_assert_stderr_eq_str("my_sokoban_bonus: not enough memory to start the"
        " game\n");
}

/* The loss and its last turn are still told: what cannot be written is said. */
Test(program, what_cannot_be_written_is_said, .init = cr_redirect_stderr)
{
    referee_t referee = { .name = "my_sokoban_bonus", .judge = rule,
        .report = silent };

    terminal.end = GAME_STUCK;
    terminal.successes_after = 0;
    cr_assert_eq(run_program(&referee), 1);
    fail_malloc_after(-1);
    fflush(stderr);
    cr_assert_stderr_eq_str("my_sokoban_bonus: the reason for the loss could"
        " not be written\nmy_sokoban_bonus: the last turn could not be"
        " written\n");
}

Test(program, a_terminal_that_cannot_start_ends_with_84,
    .init = cr_redirect_stderr)
{
    referee_t referee = { .name = "my_sokoban", .judge = rule };

    terminal.starts = false;
    cr_assert_eq(run_program(&referee), 84);
    fflush(stderr);
    cr_assert_stderr_eq_str("my_sokoban: cannot start the terminal interface:"
        " is TERM set to a known terminal?\n");
}
