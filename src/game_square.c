/*
** EPITECH PROJECT, 2023
** my_sokoban
** File description:
** What a square shows: the characters of the map file
*/

#include "game.h"

/* A storage location shows again as soon as the box or the player leaves. */
char game_square(const game_t *game, size_t square, bool *on_storage)
{
    unsigned char tile = game->map->tiles[square];

    *on_storage = tile == TILE_STORAGE;
    if (tile == TILE_WALL)
        return '#';
    if (game->boxes[square])
        return 'X';
    if (square == game->player)
        return 'P';
    return tile == TILE_STORAGE ? 'O' : ' ';
}
