/*
** EPITECH PROJECT, 2023
** my_sokoban
** File description:
** Reading the map file into memory
*/

#ifndef LOADER_H_
    #define LOADER_H_

    #include <stddef.h>
    #include "map.h"

    /*
    ** A map of MAP_MAX_SQUARES squares, newlines included, takes at most
    ** twice that many bytes: a larger file cannot be a valid map.
    */
    #define LOAD_MAX_BYTES (2 * MAP_MAX_SQUARES)

typedef enum load_status_e {
    LOAD_OK,
    LOAD_NOT_FOUND,
    LOAD_DIRECTORY,
    LOAD_NOT_REGULAR,
    LOAD_TOO_LARGE,
    LOAD_UNREADABLE,
    LOAD_READ_FAILED,
    LOAD_NO_MEMORY
} load_status_t;

load_status_t load_file(const char *path, char **text, size_t *length);
const char *load_describe(load_status_t status);

#endif /* !LOADER_H_ */
