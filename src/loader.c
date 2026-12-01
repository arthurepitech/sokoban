/*
** EPITECH PROJECT, 2023
** my_sokoban
** File description:
** Reads the map file: stat for its kind and size, then getline
*/

#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include "loader.h"

static load_status_t check_path(const char *path, size_t *size)
{
    struct stat info;

    if (stat(path, &info) != 0)
        return LOAD_NOT_FOUND;
    if (S_ISDIR(info.st_mode))
        return LOAD_DIRECTORY;
    if (!S_ISREG(info.st_mode))
        return LOAD_NOT_REGULAR;
    if (info.st_size < 0 || (size_t)info.st_size > LOAD_MAX_BYTES)
        return LOAD_TOO_LARGE;
    *size = (size_t)info.st_size;
    return LOAD_OK;
}

static bool append(char *text, size_t size, size_t *length, const char *line,
    size_t count)
{
    if (count > size - *length)
        return false;
    for (size_t i = 0; i < count; i++)
        text[*length + i] = line[i];
    *length += count;
    return true;
}

/*
** getline returns -1 at the end of the file and on a failure alike: reading
** exactly the size stat gave tells them apart, and catches a file that
** changed in the meantime.
*/
static load_status_t read_lines(FILE *file, char *text, size_t size,
    size_t *length)
{
    char *line = NULL;
    size_t capacity = 0;
    ssize_t count = getline(&line, &capacity, file);
    bool fits = true;

    *length = 0;
    while (fits && count > 0) {
        fits = append(text, size, length, line, (size_t)count);
        count = getline(&line, &capacity, file);
    }
    free(line);
    return fits && *length == size ? LOAD_OK : LOAD_READ_FAILED;
}

load_status_t load_file(const char *path, char **text, size_t *length)
{
    size_t size = 0;
    FILE *file;
    load_status_t status = check_path(path, &size);

    *text = NULL;
    *length = 0;
    if (status != LOAD_OK)
        return status;
    file = fopen(path, "r");
    if (file == NULL)
        return LOAD_UNREADABLE;
    *text = malloc(size + 1);
    status = *text == NULL ? LOAD_NO_MEMORY
        : read_lines(file, *text, size, length);
    fclose(file);
    if (status != LOAD_OK) {
        free(*text);
        *text = NULL;
    }
    return status;
}
