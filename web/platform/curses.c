/*
** EPITECH PROJECT, 2023
** my_sokoban
** File description:
** A curses for the page: drawing goes to a window in memory, and refresh
** copies it to the screen the page shows, as curses does on a terminal
*/

#include <stdlib.h>
#include "curses.h"

int LINES = 0;
int COLS = 0;

static chtype *window = NULL;
static chtype *screen = NULL;
static unsigned int refreshes = 0;

static bool inside(int y, int x)
{
    return y >= 0 && x >= 0 && y < LINES && x < COLS;
}

int erase(void)
{
    for (int i = 0; i < LINES * COLS; i++)
        window[i] = ' ';
    return OK;
}

int refresh(void)
{
    for (int i = 0; i < LINES * COLS; i++)
        screen[i] = window[i];
    refreshes++;
    return OK;
}

int move(int y, int x)
{
    return inside(y, x) ? OK : ERR;
}

int mvaddch(int y, int x, chtype ch)
{
    if (!inside(y, x))
        return ERR;
    window[y * COLS + x] = ch;
    return OK;
}

/* Stops at the end of the line, where a terminal would wrap. */
int mvaddnstr(int y, int x, const char *text, int count)
{
    if (!inside(y, x))
        return ERR;
    for (int i = 0; text[i] != '\0' && (count < 0 || i < count); i++) {
        if (x + i >= COLS)
            return ERR;
        window[y * COLS + x + i] = (unsigned char)text[i];
    }
    return OK;
}

/* A new size starts blank, as after a resize of the terminal. */
bool curses_resize(int lines, int cols)
{
    size_t cells = lines > 0 && cols > 0 ? (size_t)lines * (size_t)cols : 0;
    chtype *next_window = malloc((cells + 1) * sizeof(chtype));
    chtype *next_screen = malloc((cells + 1) * sizeof(chtype));

    if (next_window == NULL || next_screen == NULL) {
        free(next_window);
        free(next_screen);
        return false;
    }
    curses_end();
    window = next_window;
    screen = next_screen;
    LINES = cells > 0 ? lines : 0;
    COLS = cells > 0 ? cols : 0;
    erase();
    refresh();
    return true;
}

const chtype *curses_screen(void)
{
    return screen;
}

unsigned int curses_refreshes(void)
{
    return refreshes;
}

void curses_end(void)
{
    free(window);
    free(screen);
    window = NULL;
    screen = NULL;
    LINES = 0;
    COLS = 0;
}
