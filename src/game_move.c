/*
** EPITECH PROJECT, 2023
** my_sokoban
** File description:
** One step of the player, pushing the box in front of it if it can
*/

#include "game.h"

/* The square next to SQUARE, if the board goes on in that direction. */
bool game_step(const map_t *map, size_t square, direction_t direction,
    size_t *next)
{
    size_t x = square % map->width;
    size_t y = square / map->width;

    if (direction == DIRECTION_UP && y > 0)
        *next = square - map->width;
    else if (direction == DIRECTION_DOWN && y + 1 < map->height)
        *next = square + map->width;
    else if (direction == DIRECTION_LEFT && x > 0)
        *next = square - 1;
    else if (direction == DIRECTION_RIGHT && x + 1 < map->width)
        *next = square + 1;
    else
        return false;
    return true;
}

static bool is_floor(const map_t *map, size_t square)
{
    return map->tiles[square] == TILE_FLOOR
        || map->tiles[square] == TILE_STORAGE;
}

/* Floor or storage, without a box: where a box can go. */
bool game_is_free(const game_t *game, size_t square)
{
    return is_floor(game->map, square) && !game->boxes[square];
}

static void push_box(game_t *game, size_t from, size_t to)
{
    game->boxes[from] = false;
    game->boxes[to] = true;
    if (game->map->tiles[from] == TILE_STORAGE)
        game->boxes_on_storage--;
    if (game->map->tiles[to] == TILE_STORAGE)
        game->boxes_on_storage++;
}

move_t game_move(game_t *game, direction_t direction)
{
    size_t next;
    size_t beyond;
    move_t move = MOVE_WALKED;

    if (!game_step(game->map, game->player, direction, &next)
        || !is_floor(game->map, next))
        return MOVE_BLOCKED;
    if (game->boxes[next]) {
        if (!game_step(game->map, next, direction, &beyond)
            || !game_is_free(game, beyond))
            return MOVE_BLOCKED;
        push_box(game, next, beyond);
        game->pushes++;
        move = MOVE_PUSHED;
    }
    game->player = next;
    game->moves++;
    return move;
}
