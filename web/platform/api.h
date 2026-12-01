/*
** EPITECH PROJECT, 2023
** my_sokoban
** File description:
** What the page calls: the game of the terminal, one key at a time
*/

#ifndef WEB_API_H_
    #define WEB_API_H_

    #include <stddef.h>
    #include "curses.h"

int sokoban_check(const char *name, const char *text, size_t length);
int sokoban_load(const char *name, const char *text, size_t length);
const char *sokoban_message(void);
int sokoban_error(void);
unsigned int sokoban_error_line(void);
unsigned int sokoban_error_column(void);
void sokoban_unload(void);
int sokoban_resize(int lines, int cols);
int sokoban_key(int key);
int sokoban_undo(void);

int sokoban_status(void);
int sokoban_loss(void);
const char *sokoban_reason(void);
unsigned int sokoban_nodes(void);
int sokoban_exit_status(void);
unsigned int sokoban_moves(void);
unsigned int sokoban_pushes(void);
unsigned int sokoban_boxes(void);
unsigned int sokoban_stored(void);
unsigned int sokoban_width(void);
unsigned int sokoban_height(void);
int sokoban_fits(void);
int sokoban_can_undo(void);
int sokoban_ground(int y, int x);
int sokoban_mark(int y, int x);
const chtype *sokoban_screen(void);
int sokoban_lines(void);
int sokoban_cols(void);

#endif /* !WEB_API_H_ */
