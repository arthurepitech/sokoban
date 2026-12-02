/*
** EPITECH PROJECT, 2023
** my_sokoban
** File description:
** Arrow keys move, space resets, q quits; the screen is drawn again after
*/

#include <curses.h>
#include "play.h"
#include "screen.h"

bool play_direction(int key, direction_t *direction)
{
    if (key == KEY_UP)
        *direction = DIRECTION_UP;
    else if (key == KEY_DOWN)
        *direction = DIRECTION_DOWN;
    else if (key == KEY_LEFT)
        *direction = DIRECTION_LEFT;
    else if (key == KEY_RIGHT)
        *direction = DIRECTION_RIGHT;
    else
        return false;
    return true;
}

static play_event_t apply(game_t *game, int key)
{
    static const play_event_t EVENTS[] = {
        [MOVE_BLOCKED] = PLAY_BLOCKED,
        [MOVE_WALKED] = PLAY_WALKED,
        [MOVE_PUSHED] = PLAY_PUSHED,
    };
    direction_t direction;

    if (play_direction(key, &direction))
        return EVENTS[game_move(game, direction)];
    if (key == ' ') {
        game_reset(game);
        return PLAY_RESET;
    }
    return PLAY_NOTHING;
}

/*
** While the terminal is too small, the map cannot be seen: moves and reset
** wait until it is large enough again. ERR means the input is closed.
*/
play_event_t play_key(game_t *game, int key)
{
    play_event_t event = PLAY_NOTHING;

    if (key == 'q' || key == ERR)
        return PLAY_QUIT;
    if (key == KEY_RESIZE)
        event = PLAY_REDRAWN;
    else if (screen_fits(game->map))
        event = apply(game, key);
    if (event != PLAY_NOTHING)
        screen_draw(game);
    return event;
}
