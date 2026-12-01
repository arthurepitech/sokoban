/*
** EPITECH PROJECT, 2023
** my_sokoban
** File description:
** Runs the game with ncurses until it is solved, stuck or left
*/

#include <curses.h>
#include <stdio.h>
#include <term.h>
#include <unistd.h>
#include "play.h"
#include "screen.h"
#include "terminal.h"

/* Long enough to see the last move before the terminal is given back. */
static const useconds_t LAST_TURN_PAUSE = 700000;

/*
** initscr exits with status 1, the status of a lost game, on a terminal it
** cannot drive. setupterm says so first, without exiting, and without the
** memory newterm leaves allocated when it fails; newterm then starts curses.
*/
static SCREEN *start_curses(void)
{
    int error = 0;
    SCREEN *screen;

    if (setupterm(NULL, 1, &error) != OK)
        return NULL;
    del_curterm(cur_term);
    screen = newterm(NULL, stdout, stdin);
    if (screen == NULL)
        return NULL;
    cbreak();
    noecho();
    keypad(stdscr, TRUE);
    curs_set(0);
    return screen;
}

static bool changes_position(play_event_t event)
{
    return event == PLAY_WALKED || event == PLAY_PUSHED || event == PLAY_RESET;
}

/* END is GAME_PLAYING when the player left with q before the end. */
bool terminal_play(game_t *game, const referee_t *referee, game_status_t *end)
{
    SCREEN *screen = start_curses();
    play_event_t event = PLAY_NOTHING;

    if (screen == NULL)
        return false;
    screen_draw(game);
    *end = referee->judge(referee->data, game);
    while (*end == GAME_PLAYING && event != PLAY_QUIT) {
        event = play_key(game, getch());
        if (changes_position(event))
            *end = referee->judge(referee->data, game);
    }
    if (*end != GAME_PLAYING) {
        usleep(LAST_TURN_PAUSE);
        flushinp();
    }
    endwin();
    delscreen(screen);
    return true;
}
