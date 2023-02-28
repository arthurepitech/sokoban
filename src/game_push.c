/*
** EPITECH PROJECT, 2023
** my_sokoban
** File description:
** Whether a box can still be moved: the definition of a lost game
*/

#include "game.h"

static const direction_t DIRECTIONS[] = {
    DIRECTION_UP, DIRECTION_DOWN, DIRECTION_LEFT, DIRECTION_RIGHT
};

static bool box_can_go(const game_t *game, size_t box, direction_t direction)
{
    size_t beyond;

    return game_step(game->map, box, direction, &beyond)
        && game_is_free(game, beyond);
}

/*
** Looks around a square the player can reach: a box next to it that can be
** pushed ends the search; a free square joins the walk.
*/
static bool visit(game_t *game, size_t square, size_t *tail)
{
    size_t next;

    for (size_t d = 0; d < 4; d++) {
        if (!game_step(game->map, square, DIRECTIONS[d], &next))
            continue;
        if (game->boxes[next] && box_can_go(game, next, DIRECTIONS[d]))
            return true;
        if (game_is_free(game, next) && !game->reached[next]) {
            game->reached[next] = true;
            game->queue[*tail] = next;
            (*tail)++;
        }
    }
    return false;
}

/* A walk over the squares the player reaches without pushing anything. */
bool game_can_push(game_t *game)
{
    size_t head = 0;
    size_t tail = 1;

    for (size_t i = 0; i < game->map->width * game->map->height; i++)
        game->reached[i] = false;
    game->reached[game->player] = true;
    game->queue[0] = game->player;
    while (head < tail) {
        if (visit(game, game->queue[head], &tail))
            return true;
        head++;
    }
    return false;
}
