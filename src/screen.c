/*
** EPITECH PROJECT, 2023
** my_sokoban
** File description:
** Draws the map in the middle of the terminal
*/

#include <curses.h>
#include "screen.h"

/* Only the view is drawn: the playable area and its walls. */
bool screen_fits(const map_t *map)
{
    return LINES > 0 && COLS > 0 && (size_t)LINES >= map->view.height
        && (size_t)COLS >= map->view.width;
}

/* Where the top left square of the view goes, to centre it. */
void screen_origin(const map_t *map, int *top, int *left)
{
    *top = (LINES - (int)map->view.height) / 2;
    *left = (COLS - (int)map->view.width) / 2;
}

/* A box or the player standing on a storage location is drawn in bold. */
static chtype square_glyph(const game_t *game, size_t square)
{
    bool on_storage;
    char c = game_square(game, square, &on_storage);

    if (on_storage && (c == 'X' || c == 'P'))
        return (chtype)c | A_BOLD;
    return (chtype)c;
}

/* Called only when the view fits, so its sizes fit in an int. */
static void draw_map(const game_t *game)
{
    const map_t *map = game->map;
    const map_view_t *view = &map->view;
    int top;
    int left;

    screen_origin(map, &top, &left);
    for (size_t y = 0; y < view->height; y++)
        for (size_t x = 0; x < view->width; x++)
            mvaddch(top + (int)y, left + (int)x, square_glyph(game,
                (view->y + y) * map->width + view->x + x));
    move(top + (int)(game->player / map->width - view->y),
        left + (int)(game->player % map->width - view->x));
}

void screen_draw(const game_t *game)
{
    erase();
    if (screen_fits(game->map))
        draw_map(game);
    else
        screen_draw_message(game->map);
    refresh();
}
