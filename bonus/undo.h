/*
** EPITECH PROJECT, 2023
** my_sokoban
** File description:
** Bonus: undo, by playing the game again without its last move
*/

#ifndef UNDO_H_
    #define UNDO_H_

    #include <stdbool.h>
    #include <stddef.h>
    #include "game.h"

/* The moves that changed something since the last reset, in order. */
typedef struct history_s {
    direction_t *moves;
    size_t count;
    size_t capacity;
} history_t;

void history_init(history_t *history);
bool history_record(history_t *history, direction_t direction);
bool history_undo(history_t *history, game_t *game);
void history_clear(history_t *history);
void history_free(history_t *history);

#endif /* !UNDO_H_ */
