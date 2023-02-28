/*
** EPITECH PROJECT, 2023
** my_sokoban
** File description:
** Why a map was refused, in words the author of the map can act on
*/

#include "map.h"

static void add_count(text_buffer_t *out, size_t count, const char *one,
    const char *several)
{
    buffer_add_number(out, count);
    buffer_add_char(out, ' ');
    buffer_add(out, count == 1 ? one : several);
}

static void add_position(const map_report_t *report, text_buffer_t *out)
{
    buffer_add(out, "line ");
    buffer_add_number(out, report->line);
    buffer_add(out, ", column ");
    buffer_add_number(out, report->column);
    buffer_add(out, ": ");
}

static void add_byte(unsigned char byte, text_buffer_t *out)
{
    const char *digits = "0123456789abcdef";

    if (byte == '\t') {
        buffer_add(out, "a tab");
    } else if (byte == '\r') {
        buffer_add(out, "a carriage return (a Windows line ending)");
    } else if (byte > ' ' && byte < 127) {
        buffer_add_char(out, '\'');
        buffer_add_char(out, (char)byte);
        buffer_add_char(out, '\'');
    } else {
        buffer_add(out, "the byte 0x");
        buffer_add_char(out, digits[byte / 16]);
        buffer_add_char(out, digits[byte % 16]);
    }
}

static void add_size(const map_report_t *report, text_buffer_t *out)
{
    add_count(out, report->width, "column", "columns");
    buffer_add(out, " by ");
    add_count(out, report->height, "line", "lines");
}

static void describe_bad_byte(const map_report_t *report, text_buffer_t *out)
{
    add_position(report, out);
    add_byte(report->byte, out);
    buffer_add(out, " is not allowed: a map holds only spaces, newlines,"
        " '#', 'X', 'O' and 'P'");
}

static void describe_second_player(const map_report_t *report,
    text_buffer_t *out)
{
    add_position(report, out);
    buffer_add(out, "a second player 'P', the map needs exactly one");
}

static void describe_not_closed(const map_report_t *report,
    text_buffer_t *out)
{
    add_position(report, out);
    buffer_add(out, "the map is not closed: the player can walk off it here");
}

static void describe_lost_box(const map_report_t *report, text_buffer_t *out)
{
    add_position(report, out);
    buffer_add(out, "the player can never reach this box 'X': it is in a room"
        " closed by walls");
}

static void describe_lost_storage(const map_report_t *report,
    text_buffer_t *out)
{
    add_position(report, out);
    buffer_add(out, "the player can never reach this storage location 'O': it"
        " is in a room closed by walls");
}

static void describe_counts(const map_report_t *report, text_buffer_t *out)
{
    add_count(out, report->boxes, "box 'X'", "boxes 'X'");
    buffer_add(out, " but only ");
    add_count(out, report->storage, "storage location 'O'",
        "storage locations 'O'");
}

static void describe_too_large(const map_report_t *report, text_buffer_t *out)
{
    buffer_add(out, "the map is too large: ");
    add_size(report, out);
}

static void describe_no_memory(const map_report_t *report, text_buffer_t *out)
{
    buffer_add(out, "not enough memory for a map of ");
    add_size(report, out);
}

static const char *const FIXED_MESSAGES[MAP_NO_MEMORY + 1] = {
    [MAP_OK] = "the map is valid",
    [MAP_EMPTY] = "the map is empty",
    [MAP_NO_PLAYER] = "no player 'P' on the map",
    [MAP_NO_BOX] = "no box 'X' on the map",
};

static void (*const DESCRIBERS[MAP_NO_MEMORY + 1])(const map_report_t *,
    text_buffer_t *) = {
    [MAP_BAD_CHARACTER] = describe_bad_byte,
    [MAP_SEVERAL_PLAYERS] = describe_second_player,
    [MAP_NOT_CLOSED] = describe_not_closed,
    [MAP_UNREACHABLE_BOX] = describe_lost_box,
    [MAP_UNREACHABLE_STORAGE] = describe_lost_storage,
    [MAP_TOO_FEW_STORAGE] = describe_counts,
    [MAP_TOO_LARGE] = describe_too_large,
    [MAP_NO_MEMORY] = describe_no_memory,
};

void map_describe(const map_report_t *report, text_buffer_t *out)
{
    if (DESCRIBERS[report->status] != NULL)
        DESCRIBERS[report->status](report, out);
    else
        buffer_add(out, FIXED_MESSAGES[report->status]);
}
