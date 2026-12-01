/*
** EPITECH PROJECT, 2023
** my_sokoban
** File description:
** The warehouse map: read from text, normalised, or refused with the reason
*/

#ifndef MAP_H_
    #define MAP_H_

    #include <stdbool.h>
    #include <stddef.h>
    #include "text.h"

    /* Far more than any terminal shows, and a bound on the memory of a map. */
    #define MAP_MAX_SQUARES ((size_t)1 << 20)

/*
** The static layer: what stays in place on a square. Boxes and the player
** are the dynamic state, kept apart. OUTSIDE is what the player can never
** reach: past the end of a shorter line, floor behind walls, and walls that
** touch no square the player reaches. It blocks, and is never drawn.
*/
typedef enum tile_e {
    TILE_OUTSIDE,
    TILE_FLOOR,
    TILE_STORAGE,
    TILE_WALL
} tile_t;

/* The part of the grid that is drawn: the playable area and its walls. */
typedef struct map_view_s {
    size_t x;
    size_t y;
    size_t width;
    size_t height;
} map_view_t;

/* Squares are numbered line by line over the whole grid: y * width + x. */
typedef struct map_s {
    size_t width;
    size_t height;
    unsigned char *tiles;
    bool *boxes;
    size_t player;
    size_t box_count;
    size_t storage_count;
    map_view_t view;
} map_t;

/* In the order of the checks: the first that fails is the one reported. */
typedef enum map_status_e {
    MAP_OK,
    MAP_EMPTY,
    MAP_BAD_CHARACTER,
    MAP_NO_PLAYER,
    MAP_SEVERAL_PLAYERS,
    MAP_TOO_LARGE,
    MAP_NOT_CLOSED,
    MAP_UNREACHABLE_BOX,
    MAP_UNREACHABLE_STORAGE,
    MAP_NO_BOX,
    MAP_TOO_FEW_STORAGE,
    MAP_NO_MEMORY
} map_status_t;

/* Why a map was refused, and where: lines and columns count from 1. */
typedef struct map_report_s {
    map_status_t status;
    size_t line;
    size_t column;
    unsigned char byte;
    size_t width;
    size_t height;
    size_t boxes;
    size_t storage;
} map_report_t;

map_status_t map_parse(map_t *map, const char *text, size_t length,
    map_report_t *report);
map_status_t map_normalise(map_t *map, map_report_t *report);
void map_free(map_t *map);
void map_describe(const map_report_t *report, text_buffer_t *out);

#endif /* !MAP_H_ */
