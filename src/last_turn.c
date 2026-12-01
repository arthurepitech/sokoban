/*
** EPITECH PROJECT, 2023
** my_sokoban
** File description:
** Prints the last turn once the terminal is given back
*/

#include <stdlib.h>
#include "terminal.h"
#include "text.h"

/* Up to the last square drawn on line Y of the view; outside squares inside are spaces. */
static size_t line_length(const map_t *map, size_t y)
{
    size_t length = 0;

    for (size_t x = 0; x < map->view.width; x++)
        if (map->tiles[(map->view.y + y) * map->width + map->view.x + x]
            != TILE_OUTSIDE)
            length = x + 1;
    return length;
}

static bool print_line(const game_t *game, size_t y, char *line)
{
    const map_t *map = game->map;
    size_t length = line_length(map, y);
    bool on_storage;

    for (size_t x = 0; x < length; x++)
        line[x] = game_square(game, (map->view.y + y) * map->width
            + map->view.x + x, &on_storage);
    line[length] = '\n';
    return write_all(1, line, length + 1);
}

/*
** The game ran on the terminal's alternate screen, which closes with it:
** the board as the last move left it is written on the standard output,
** where it stays.
*/
bool print_last_turn(const game_t *game)
{
    char *line = malloc(game->map->view.width + 1);
    bool written = line != NULL;

    for (size_t y = 0; written && y < game->map->view.height; y++)
        written = print_line(game, y, line);
    free(line);
    return written;
}
