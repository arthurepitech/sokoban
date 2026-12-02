/*
** EPITECH PROJECT, 2023
** my_sokoban
** File description:
** What each key does: shared by the terminal and the browser
*/

#ifndef PLAY_H_
    #define PLAY_H_

    #include <stdbool.h>
    #include "game.h"

typedef enum play_event_e {
    PLAY_NOTHING,
    PLAY_BLOCKED,
    PLAY_WALKED,
    PLAY_PUSHED,
    PLAY_RESET,
    PLAY_REDRAWN,
    PLAY_QUIT
} play_event_t;

bool play_direction(int key, direction_t *direction);
play_event_t play_key(game_t *game, int key);

#endif /* !PLAY_H_ */
