/*
** EPITECH PROJECT, 2023
** my_sokoban
** File description:
** Why the map file could not be read
*/

#include "loader.h"

/*
** Without errno, which the subject does not list, a failed stat cannot tell
** a missing file from a folder that cannot be searched: both are said.
*/
static const char *const LOAD_MESSAGES[LOAD_NO_MEMORY + 1] = {
    [LOAD_OK] = "the file was read",
    [LOAD_NOT_FOUND] = "no such file, or no permission to reach it",
    [LOAD_DIRECTORY] = "this is a directory, not a map file",
    [LOAD_NOT_REGULAR] = "not a regular file",
    [LOAD_TOO_LARGE] = "the file is too large to be a map",
    [LOAD_UNREADABLE] = "the file cannot be opened for reading",
    [LOAD_READ_FAILED] = "the file could not be read to its end",
    [LOAD_NO_MEMORY] = "not enough memory to read the file",
};

const char *load_describe(load_status_t status)
{
    return LOAD_MESSAGES[status];
}
