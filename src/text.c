/*
** EPITECH PROJECT, 2023
** my_sokoban
** File description:
** Strings, numbers and output without the C library's string functions
*/

#include <unistd.h>
#include "text.h"

size_t text_length(const char *text)
{
    size_t length = 0;

    while (text[length] != '\0')
        length++;
    return length;
}

bool text_equal(const char *left, const char *right)
{
    size_t i = 0;

    while (left[i] != '\0' && left[i] == right[i])
        i++;
    return left[i] == right[i];
}

/* write may stop early on a pipe or a terminal: it is called until all is out. */
bool write_all(int fd, const char *data, size_t length)
{
    ssize_t written;

    while (length > 0) {
        written = write(fd, data, length);
        if (written <= 0)
            return false;
        data += written;
        length -= (size_t)written;
    }
    return true;
}

bool write_text(int fd, const char *text)
{
    return write_all(fd, text, text_length(text));
}
