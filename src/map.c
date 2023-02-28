/*
** EPITECH PROJECT, 2023
** my_sokoban
** File description:
** Reads a map from text: a first pass checks the characters, a second one
** fills the grid, then the map is normalised and its counts checked
*/

#include <stdlib.h>
#include "map.h"

/* Counts of the first pass; column is the column of the next byte. */
typedef struct scan_s {
    size_t line;
    size_t column;
    size_t width;
    size_t height;
    size_t players;
    size_t boxes;
    size_t storage;
    size_t walls;
} scan_t;

static void end_line(scan_t *scan)
{
    if (scan->column - 1 > scan->width)
        scan->width = scan->column - 1;
    scan->height++;
    scan->line++;
    scan->column = 1;
}

static void count_square(scan_t *scan, char c, map_report_t *report)
{
    if (c == 'P') {
        scan->players++;
        if (scan->players == 2) {
            report->line = scan->line;
            report->column = scan->column;
        }
    }
    scan->boxes += c == 'X';
    scan->storage += c == 'O';
    scan->walls += c == '#';
    scan->column++;
}

/* The subject's characters: SPACE, '\n', '#', 'X', 'O' and 'P'. */
static bool is_map_character(unsigned char c)
{
    return c == ' ' || c == '\n' || c == '#' || c == 'X' || c == 'O'
        || c == 'P';
}

static bool scan_text(scan_t *scan, const char *text, size_t length,
    map_report_t *report)
{
    unsigned char c;

    for (size_t i = 0; i < length; i++) {
        c = (unsigned char)text[i];
        if (!is_map_character(c)) {
            report->line = scan->line;
            report->column = scan->column;
            report->byte = c;
            return false;
        }
        if (c == '\n')
            end_line(scan);
        else
            count_square(scan, (char)c, report);
    }
    if (length > 0 && text[length - 1] != '\n')
        end_line(scan);
    return true;
}

static map_status_t check_text(const scan_t *scan, map_report_t *report)
{
    report->width = scan->width;
    report->height = scan->height;
    report->boxes = scan->boxes;
    report->storage = scan->storage;
    if (scan->players + scan->boxes + scan->storage + scan->walls == 0)
        return MAP_EMPTY;
    if (scan->players == 0)
        return MAP_NO_PLAYER;
    if (scan->players > 1)
        return MAP_SEVERAL_PLAYERS;
    if (scan->width > MAP_MAX_SQUARES / scan->height)
        return MAP_TOO_LARGE;
    return MAP_OK;
}

/* After normalisation, every box and storage location is one the player reaches. */
static map_status_t check_counts(const map_t *map)
{
    if (map->box_count == 0)
        return MAP_NO_BOX;
    if (map->box_count > map->storage_count)
        return MAP_TOO_FEW_STORAGE;
    return MAP_OK;
}

static void reset_report(map_report_t *report)
{
    report->status = MAP_OK;
    report->line = 0;
    report->column = 0;
    report->byte = 0;
    report->width = 0;
    report->height = 0;
    report->boxes = 0;
    report->storage = 0;
}

static void start_scan(scan_t *scan)
{
    scan->line = 1;
    scan->column = 1;
    scan->width = 0;
    scan->height = 0;
    scan->players = 0;
    scan->boxes = 0;
    scan->storage = 0;
    scan->walls = 0;
}

/* The text was checked by scan_text: it holds only map characters. */
static void place(map_t *map, size_t square, char c)
{
    if (c == '#')
        map->tiles[square] = TILE_WALL;
    else
        map->tiles[square] = c == 'O' ? TILE_STORAGE : TILE_FLOOR;
    map->boxes[square] = c == 'X';
    if (c == 'P')
        map->player = square;
}

static void pad_line(map_t *map, size_t x, size_t y)
{
    for (; x < map->width; x++) {
        map->tiles[y * map->width + x] = TILE_OUTSIDE;
        map->boxes[y * map->width + x] = false;
    }
}

static void fill(map_t *map, const char *text, size_t length)
{
    size_t x = 0;
    size_t y = 0;

    for (size_t i = 0; i < length; i++) {
        if (text[i] == '\n') {
            pad_line(map, x, y);
            x = 0;
            y++;
            continue;
        }
        place(map, y * map->width + x, text[i]);
        x++;
    }
    if (y < map->height)
        pad_line(map, x, y);
}

static map_status_t build(map_t *map, const scan_t *scan, const char *text,
    size_t length)
{
    size_t squares = scan->width * scan->height;

    map->tiles = malloc(squares);
    map->boxes = malloc(squares * sizeof(bool));
    if (map->tiles == NULL || map->boxes == NULL) {
        map_free(map);
        return MAP_NO_MEMORY;
    }
    map->width = scan->width;
    map->height = scan->height;
    map->box_count = scan->boxes;
    map->storage_count = scan->storage;
    fill(map, text, length);
    return MAP_OK;
}

map_status_t map_parse(map_t *map, const char *text, size_t length,
    map_report_t *report)
{
    scan_t scan;

    start_scan(&scan);
    reset_report(report);
    map->tiles = NULL;
    map->boxes = NULL;
    if (!scan_text(&scan, text, length, report)) {
        report->status = MAP_BAD_CHARACTER;
        return report->status;
    }
    report->status = check_text(&scan, report);
    if (report->status == MAP_OK)
        report->status = build(map, &scan, text, length);
    if (report->status == MAP_OK)
        report->status = map_normalise(map, report);
    if (report->status == MAP_OK)
        report->status = check_counts(map);
    if (report->status != MAP_OK)
        map_free(map);
    return report->status;
}

void map_free(map_t *map)
{
    free(map->tiles);
    free(map->boxes);
    map->tiles = NULL;
    map->boxes = NULL;
}
