/*
** EPITECH PROJECT, 2023
** my_sokoban
** File description:
** ./my_sokoban map: 0 when solved, 1 when no box can move, 84 on error
*/

#include "referee.h"

static game_status_t subject_rule(void *data, game_t *game)
{
    (void)data;
    return game_status(game);
}

int main(int argc, char **argv)
{
    static const referee_t SUBJECT = { .name = "my_sokoban",
        .judge = subject_rule };

    return program_run(argc, argv, &SUBJECT);
}
