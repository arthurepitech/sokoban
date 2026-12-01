/*
** EPITECH PROJECT, 2023
** my_sokoban
** File description:
** Normalises a map from the squares the player can reach: the map must be
** closed, every box and storage location reachable, and what the player can
** never reach becomes outside, which is not drawn
*/

#include <stdlib.h>
#include "map.h"

static bool is_open(const map_t *map, size_t square)
{
    return map->tiles[square] == TILE_FLOOR
        || map->tiles[square] == TILE_STORAGE;
}

static void visit(const map_t *map, size_t next, bool *reached,
    unsigned int *queue, size_t *tail)
{
    if (!is_open(map, next) || reached[next])
        return;
    reached[next] = true;
    queue[*tail] = (unsigned int)next;
    (*tail)++;
}

/* The squares the player can reach: walls stop it, boxes do not (it may push them). */
static void flood(const map_t *map, bool *reached, unsigned int *queue)
{
    size_t head = 0;
    size_t tail = 1;
    size_t at;

    for (size_t s = 0; s < map->width * map->height; s++)
        reached[s] = false;
    reached[map->player] = true;
    queue[0] = (unsigned int)map->player;
    while (head < tail) {
        at = queue[head++];
        if (at % map->width > 0)
            visit(map, at - 1, reached, queue, &tail);
        if (at % map->width + 1 < map->width)
            visit(map, at + 1, reached, queue, &tail);
        if (at >= map->width)
            visit(map, at - map->width, reached, queue, &tail);
        if (at + map->width < map->width * map->height)
            visit(map, at + map->width, reached, queue, &tail);
    }
}

/* A reached square at the edge of the grid or next to nothing: the player could walk off. */
static bool leaks(const map_t *map, size_t square)
{
    size_t x = square % map->width;
    size_t y = square / map->width;

    if (x == 0 || y == 0 || x + 1 == map->width || y + 1 == map->height)
        return true;
    return map->tiles[square - 1] == TILE_OUTSIDE
        || map->tiles[square + 1] == TILE_OUTSIDE
        || map->tiles[square - map->width] == TILE_OUTSIDE
        || map->tiles[square + map->width] == TILE_OUTSIDE;
}

static map_status_t locate(const map_t *map, size_t square,
    map_status_t status, map_report_t *report)
{
    report->line = square / map->width + 1;
    report->column = square % map->width + 1;
    return status;
}

/* The first problem in reading order: an opening, then a box or storage out of reach. */
static map_status_t check_reach(const map_t *map, const bool *reached,
    map_report_t *report)
{
    size_t squares = map->width * map->height;

    for (size_t s = 0; s < squares; s++)
        if (reached[s] && leaks(map, s))
            return locate(map, s, MAP_NOT_CLOSED, report);
    for (size_t s = 0; s < squares; s++) {
        if (reached[s])
            continue;
        if (map->boxes[s])
            return locate(map, s, MAP_UNREACHABLE_BOX, report);
        if (map->tiles[s] == TILE_STORAGE)
            return locate(map, s, MAP_UNREACHABLE_STORAGE, report);
    }
    return MAP_OK;
}

static bool touches(const map_t *map, const bool *reached, size_t square)
{
    size_t x = square % map->width;
    size_t y = square / map->width;

    for (size_t ny = y == 0 ? 0 : y - 1; ny <= y + 1 && ny < map->height; ny++)
        for (size_t nx = x == 0 ? 0 : x - 1;
            nx <= x + 1 && nx < map->width; nx++)
            if (reached[ny * map->width + nx])
                return true;
    return false;
}

/* What the player can never reach, and walls next to none of it, become outside. */
static void classify(map_t *map, const bool *reached)
{
    for (size_t s = 0; s < map->width * map->height; s++)
        if (!reached[s] && (map->tiles[s] != TILE_WALL
            || !touches(map, reached, s)))
            map->tiles[s] = TILE_OUTSIDE;
}

/* The smallest rectangle holding every square that is drawn. */
static void frame(map_t *map)
{
    size_t left = map->width;
    size_t top = map->height;
    size_t right = 0;
    size_t bottom = 0;

    for (size_t s = 0; s < map->width * map->height; s++) {
        if (map->tiles[s] == TILE_OUTSIDE)
            continue;
        left = s % map->width < left ? s % map->width : left;
        right = s % map->width > right ? s % map->width : right;
        top = s / map->width < top ? s / map->width : top;
        bottom = s / map->width;
    }
    map->view.x = left;
    map->view.y = top;
    map->view.width = right - left + 1;
    map->view.height = bottom - top + 1;
}

/* Normalising a map twice gives the same map. */
map_status_t map_normalise(map_t *map, map_report_t *report)
{
    size_t squares = map->width * map->height;
    bool *reached = malloc(squares * sizeof(bool));
    unsigned int *queue = malloc(squares * sizeof(unsigned int));
    map_status_t status = MAP_NO_MEMORY;

    if (reached != NULL && queue != NULL) {
        flood(map, reached, queue);
        status = check_reach(map, reached, report);
    }
    if (status == MAP_OK) {
        classify(map, reached);
        frame(map);
    }
    free(reached);
    free(queue);
    return status;
}
