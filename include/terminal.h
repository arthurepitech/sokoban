/*
** EPITECH PROJECT, 2023
** my_sokoban
** File description:
** The game in the terminal, from the first drawing to the last turn
*/

#ifndef TERMINAL_H_
    #define TERMINAL_H_

    #include <stdbool.h>
    #include "game.h"
    #include "referee.h"

bool terminal_play(game_t *game, const referee_t *referee,
    game_status_t *end);
bool print_last_turn(const game_t *game);

#endif /* !TERMINAL_H_ */
