/*
** EPITECH PROJECT, 2023
** my_sokoban
** File description:
** ./my_sokoban_bonus map: the game of the subject, lost as soon as a move
** makes the level impossible, not only once no box can move. It says why,
** then prints the last turn and exits with 1, like a lost game.
*/

#include "deadlock.h"
#include "referee.h"
#include "text.h"

static bool start(void *data, const map_t *map)
{
    return analysis_init(data, map, ANALYSIS_BUDGET);
}

/* The analysis applies the subject's rule first: a loss always has its reason. */
static game_status_t judge(void *data, game_t *game)
{
    if (analysis_check(data, game) == VERDICT_LOST)
        return GAME_STUCK;
    return game_status(game);
}

static bool report(void *data)
{
    char storage[256];
    text_buffer_t reason;

    buffer_init(&reason, storage, sizeof(storage));
    buffer_add(&reason, "Lost: ");
    loss_describe(data, &reason);
    buffer_add(&reason, "\n");
    return write_text(1, reason.data);
}

static void stop(void *data)
{
    analysis_free(data);
}

int main(int argc, char **argv)
{
    analysis_t analysis;
    const referee_t analyst = { "my_sokoban_bonus", start, judge, report, stop,
        &analysis };

    return program_run(argc, argv, &analyst);
}
