/*
** EPITECH PROJECT, 2023
** my_sokoban
** File description:
** Error messages: "my_sokoban: PATH: DETAIL", on the error output
*/

#include "errors.h"

static const char SEPARATOR[] = ": ";

/* PROGRAM: PATH: DETAIL, or PROGRAM: DETAIL without a path, on the error output. */
void error_write(const char *program, const char *path, const char *detail)
{
    write_text(2, program);
    write_text(2, SEPARATOR);
    if (path != NULL) {
        write_text(2, path);
        write_text(2, SEPARATOR);
    }
    write_text(2, detail);
    write_text(2, "\n");
}

/* The same message, in a buffer: for the page, which has no error output. */
void error_format(text_buffer_t *out, const char *program, const char *path,
    const char *detail)
{
    buffer_add(out, program);
    buffer_add(out, SEPARATOR);
    if (path != NULL) {
        buffer_add(out, path);
        buffer_add(out, SEPARATOR);
    }
    buffer_add(out, detail);
    buffer_add_char(out, '\n');
}
