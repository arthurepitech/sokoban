/*
** EPITECH PROJECT, 2023
** my_sokoban
** File description:
** Error messages, the same in the terminal and on the page
*/

#ifndef ERRORS_H_
    #define ERRORS_H_

    #include "text.h"

void error_write(const char *program, const char *path, const char *detail);
void error_format(text_buffer_t *out, const char *program, const char *path,
    const char *detail);

#endif /* !ERRORS_H_ */
