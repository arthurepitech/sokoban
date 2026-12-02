/*
** EPITECH PROJECT, 2023
** my_sokoban
** File description:
** The state of a game, and the reset to the map as it was read
*/

#include <stdlib.h>
#include "game.h"

bool game_init(game_t *game, const map_t *map)
{
    size_t squares = map->width * map->height;

    game->map = map;
    game->boxes = malloc(squares * sizeof(bool));
    game->queue = malloc(squares * sizeof(size_t));
    game->reached = malloc(squares * sizeof(bool));
    if (game->boxes == NULL || game->queue == NULL || game->reached == NULL) {
        game_free(game);
        return false;
    }
    game_reset(game);
    return true;
}

void game_free(game_t *game)
{
    free(game->boxes);
    free(game->queue);
    free(game->reached);
    game->boxes = NULL;
    game->queue = NULL;
    game->reached = NULL;
}

/* The subject's characters cannot put a box on storage: none starts there. */
void game_reset(game_t *game)
{
    const map_t *map = game->map;

    for (size_t i = 0; i < map->width * map->height; i++)
        game->boxes[i] = map->boxes[i];
    game->boxes_on_storage = 0;
    game->player = map->player;
    game->moves = 0;
    game->pushes = 0;
}

game_status_t game_status(game_t *game)
{
    if (game->boxes_on_storage == game->map->box_count)
        return GAME_SOLVED;
    return game_can_push(game) ? GAME_PLAYING : GAME_STUCK;
}

int game_exit_status(game_status_t status)
{
    return status == GAME_SOLVED ? 0 : 1;
}
