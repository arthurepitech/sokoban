/*
** EPITECH PROJECT, 2023
** my_sokoban
** File description:
** Drawing the game with curses: the map, or the message to enlarge
*/

#ifndef SCREEN_H_
    #define SCREEN_H_

    #include <stdbool.h>
    #include "game.h"

bool screen_fits(const map_t *map);
void screen_origin(const map_t *map, int *top, int *left);
void screen_draw(const game_t *game);
void screen_draw_message(const map_t *map);

#endif /* !SCREEN_H_ */
