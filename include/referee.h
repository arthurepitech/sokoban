/*
** EPITECH PROJECT, 2023
** my_sokoban
** File description:
** Who says when the game is over: the subject's rule, or the bonus analysis
*/

#ifndef REFEREE_H_
    #define REFEREE_H_

    #include <stdbool.h>
    #include "game.h"

/*
** name is the program's, in its usage and its messages. judge runs once
** before the first key and after each move or reset: any status but
** GAME_PLAYING ends the game. start and stop, when set, frame a game;
** report, when set, writes why the game was lost, before the last turn.
*/
typedef struct referee_s {
    const char *name;
    bool (*start)(void *data, const map_t *map);
    game_status_t (*judge)(void *data, game_t *game);
    bool (*report)(void *data);
    void (*stop)(void *data);
    void *data;
} referee_t;

int program_run(int argc, char **argv, const referee_t *referee);

#endif /* !REFEREE_H_ */
