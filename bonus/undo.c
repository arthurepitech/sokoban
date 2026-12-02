/*
** EPITECH PROJECT, 2023
** my_sokoban
** File description:
** Bonus: undo, by playing the game again without its last move
*/

#include <stdlib.h>
#include "undo.h"

void history_init(history_t *history)
{
    history->moves = NULL;
    history->count = 0;
    history->capacity = 0;
}

static bool grow(history_t *history)
{
    size_t capacity = history->capacity == 0 ? 64 : history->capacity * 2;
    direction_t *moves = malloc(capacity * sizeof(direction_t));

    if (moves == NULL)
        return false;
    for (size_t i = 0; i < history->count; i++)
        moves[i] = history->moves[i];
    free(history->moves);
    history->moves = moves;
    history->capacity = capacity;
    return true;
}

bool history_record(history_t *history, direction_t direction)
{
    if (history->count == history->capacity && !grow(history))
        return false;
    history->moves[history->count] = direction;
    history->count++;
    return true;
}

/*
** The rules stay in game_move: the game restarts and replays every move but
** the last one, so it ends exactly where it was one move earlier.
*/
bool history_undo(history_t *history, game_t *game)
{
    if (history->count == 0)
        return false;
    history->count--;
    game_reset(game);
    for (size_t i = 0; i < history->count; i++)
        game_move(game, history->moves[i]);
    return true;
}

void history_clear(history_t *history)
{
    history->count = 0;
}

void history_free(history_t *history)
{
    free(history->moves);
    history_init(history);
}
