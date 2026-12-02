/*
** EPITECH PROJECT, 2023
** my_sokoban
** File description:
** A curses for the page: the few calls the game draws with, on a grid of
** characters in memory that the page reads and shows
*/

#ifndef WEB_CURSES_H_
    #define WEB_CURSES_H_

    #include <stdbool.h>

    #define OK 0
    #define ERR (-1)

    /* The values of ncurses, so that a key code means the same thing. */
    #define A_CHARTEXT 0xffU
    #define A_BOLD 0x200000U
    #define KEY_DOWN 0402
    #define KEY_UP 0403
    #define KEY_LEFT 0404
    #define KEY_RIGHT 0405
    #define KEY_RESIZE 0632

typedef unsigned int chtype;

extern int LINES;
extern int COLS;

int erase(void);
int refresh(void);
int move(int y, int x);
int mvaddch(int y, int x, chtype ch);
int mvaddnstr(int y, int x, const char *text, int count);

/*
** What a terminal does on its own: its size, and showing what refresh
** sent. curses_screen holds LINES * COLS cells, line by line.
*/
bool curses_resize(int lines, int cols);
const chtype *curses_screen(void);
unsigned int curses_refreshes(void);
void curses_end(void);

#endif /* !WEB_CURSES_H_ */
