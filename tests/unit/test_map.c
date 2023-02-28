/*
** EPITECH PROJECT, 2023
** my_sokoban
** File description:
** Unit tests: reading a map, and every reason to refuse one
*/

#include <stdlib.h>
#include "helpers.h"

static map_status_t parse(const char *text, size_t length,
    map_report_t *report)
{
    map_t map;
    map_status_t status = map_parse(&map, text, length, report);

    map_free(&map);
    return status;
}

static map_status_t parse_text(const char *text, map_report_t *report)
{
    return parse(text, text_length(text), report);
}

static void expect_message(const map_report_t *report, const char *message)
{
    char storage[256];
    text_buffer_t buffer;

    buffer_init(&buffer, storage, sizeof(storage));
    map_describe(report, &buffer);
    cr_assert_str_eq(storage, message);
}

Test(map, reads_sizes_player_and_counts)
{
    map_t map;
    map_report_t report;
    const char *text = "#######\n#P X O#\n# XO  #\n#######\n";

    cr_assert_eq(map_parse(&map, text, text_length(text), &report), MAP_OK);
    cr_assert_eq(map.width, 7);
    cr_assert_eq(map.height, 4);
    cr_assert_eq(map.player, 1 * 7 + 1);
    cr_assert_eq(map.box_count, 2);
    cr_assert_eq(map.storage_count, 2);
    cr_assert_eq(map.tiles[0], TILE_WALL);
    cr_assert_eq(map.tiles[7 + 1], TILE_FLOOR);
    cr_assert(map.boxes[7 + 3]);
    cr_assert_eq(map.tiles[7 + 3], TILE_FLOOR);
    cr_assert_eq(map.tiles[7 + 5], TILE_STORAGE);
    cr_assert_not(map.boxes[7 + 5]);
    map_free(&map);
    cr_assert_null(map.tiles);
}

Test(map, the_last_newline_is_optional)
{
    map_t with;
    map_t without;
    map_report_t report;

    cr_assert_eq(map_parse(&with, "#####\n#PXO#\n#####\n", 18, &report),
        MAP_OK);
    cr_assert_eq(map_parse(&without, "#####\n#PXO#\n#####", 17, &report),
        MAP_OK);
    cr_assert_eq(with.height, 3);
    cr_assert_eq(without.height, 3);
    cr_assert_eq(with.width, without.width);
    map_free(&with);
    map_free(&without);
}

/* The grid of the map, line by line: one character per tile, '.' for outside. */
static void expect_tiles(const map_t *map, const char *expected)
{
    char shown[512];
    text_buffer_t buffer;
    const char glyphs[] = { [TILE_OUTSIDE] = '.', [TILE_FLOOR] = ' ',
        [TILE_STORAGE] = 'O', [TILE_WALL] = '#' };

    buffer_init(&buffer, shown, sizeof(shown));
    for (size_t y = 0; y < map->height; y++) {
        for (size_t x = 0; x < map->width; x++)
            buffer_add_char(&buffer, glyphs[map->tiles[y * map->width + x]]);
        buffer_add_char(&buffer, '\n');
    }
    cr_assert_str_eq(shown, expected);
}

Test(map, what_the_player_never_reaches_is_outside)
{
    map_t map;
    map_report_t report;
    const char *text = " ####      ####   \n #P ####   #  #\n # X  O#   ####\n"
        " ######\n\n   ##\n";

    cr_assert_eq(map_parse(&map, text, text_length(text), &report), MAP_OK);
    cr_assert_eq(map.width, 18);
    cr_assert_eq(map.height, 6);
    expect_tiles(&map, ".####.............\n.#  ####..........\n.#    O#..........\n"
        ".######...........\n..................\n..................\n");
    cr_assert_eq(map.view.x, 1);
    cr_assert_eq(map.view.y, 0);
    cr_assert_eq(map.view.width, 7);
    cr_assert_eq(map.view.height, 4);
    cr_assert(map.boxes[2 * 18 + 3]);
    cr_assert_eq(map.player, 1 * 18 + 2);
    map_free(&map);
}

Test(map, walls_everywhere_keep_only_those_around_the_room)
{
    map_t map;
    map_report_t report;
    const char *text = "##########\n##########\n###P XO###\n##########\n";

    cr_assert_eq(map_parse(&map, text, text_length(text), &report), MAP_OK);
    expect_tiles(&map, "..........\n..######..\n..#   O#..\n..######..\n");
    map_free(&map);
}

Test(map, normalising_twice_changes_nothing)
{
    map_t map;
    map_report_t report;
    const char *text = "  ###  \n  #P####\n  # X O#\n  ######   \n";
    unsigned char before[64];
    map_view_t view;

    cr_assert_eq(map_parse(&map, text, text_length(text), &report), MAP_OK);
    for (size_t s = 0; s < map.width * map.height; s++)
        before[s] = map.tiles[s];
    view = map.view;
    cr_assert_eq(map_normalise(&map, &report), MAP_OK);
    for (size_t s = 0; s < map.width * map.height; s++)
        cr_assert_eq(map.tiles[s], before[s], "square %zu", s);
    cr_assert_eq(map.view.x, view.x);
    cr_assert_eq(map.view.width, view.width);
    cr_assert_eq(map.view.height, view.height);
    map_free(&map);
}

Test(map, refuses_a_map_the_player_can_walk_off)
{
    map_report_t report;

    cr_assert_eq(parse_text("#####\n#P X O\n#####\n", &report), MAP_NOT_CLOSED);
    expect_message(&report, "line 2, column 6: the map is not closed: the "
        "player can walk off it here");
    cr_assert_eq(parse_text("#####\n#PXO#\n## ##\n", &report), MAP_NOT_CLOSED);
    cr_assert_eq(report.line, 3);
    cr_assert_eq(report.column, 3);
    cr_assert_eq(parse_text("######\n#PXO #\n##\n#####\n", &report),
        MAP_NOT_CLOSED);
    cr_assert_eq(report.line, 2);
    cr_assert_eq(report.column, 3);
    cr_assert_eq(parse_text("P", &report), MAP_NOT_CLOSED);
}

Test(map, refuses_boxes_and_storage_the_player_can_never_reach)
{
    map_report_t report;

    cr_assert_eq(parse_text("#######\n#P O# #\n#   #X#\n#######\n", &report),
        MAP_UNREACHABLE_BOX);
    expect_message(&report, "line 3, column 6: the player can never reach "
        "this box 'X': it is in a room closed by walls");
    cr_assert_eq(parse_text("#######\n#PXO#O#\n#######\n", &report),
        MAP_UNREACHABLE_STORAGE);
    expect_message(&report, "line 2, column 6: the player can never reach "
        "this storage location 'O': it is in a room closed by walls");
}

Test(map, an_empty_closed_room_is_left_out)
{
    map_t map;
    map_report_t report;
    const char *text = "##########\n#PXO#    #\n#####    #\n    ######\n";

    cr_assert_eq(map_parse(&map, text, text_length(text), &report), MAP_OK);
    cr_assert_eq(map.view.width, 5);
    cr_assert_eq(map.view.height, 3);
    map_free(&map);
}

Test(map, more_storage_than_boxes_is_valid)
{
    map_report_t report;

    cr_assert_eq(parse_text("#######\n#P XOO#\n#######\n", &report), MAP_OK);
    cr_assert_eq(report.boxes, 1);
    cr_assert_eq(report.storage, 2);
}

Test(map, refuses_an_empty_map)
{
    map_report_t report;

    cr_assert_eq(parse("", 0, &report), MAP_EMPTY);
    expect_message(&report, "the map is empty");
    cr_assert_eq(parse(" \n  \n\n", 6, &report), MAP_EMPTY);
}

Test(map, refuses_other_characters_where_they_are)
{
    map_report_t report;

    cr_assert_eq(parse("#####\n#PXO#\n##a##\n", 18, &report),
        MAP_BAD_CHARACTER);
    cr_assert_eq(report.line, 3);
    cr_assert_eq(report.column, 3);
    cr_assert_eq(report.byte, 'a');
    expect_message(&report, "line 3, column 3: 'a' is not allowed: a map holds"
        " only spaces, newlines, '#', 'X', 'O' and 'P'");
}

Test(map, names_tabs_carriage_returns_and_other_bytes)
{
    map_report_t report;

    parse("#\t#", 3, &report);
    expect_message(&report, "line 1, column 2: a tab is not allowed: a map "
        "holds only spaces, newlines, '#', 'X', 'O' and 'P'");
    parse("#PXO#\r\n", 7, &report);
    expect_message(&report, "line 1, column 6: a carriage return (a Windows "
        "line ending) is not allowed: a map holds only spaces, newlines, '#',"
        " 'X', 'O' and 'P'");
    parse("#P\xc3\xa9", 4, &report);
    expect_message(&report, "line 1, column 3: the byte 0xc3 is not allowed: "
        "a map holds only spaces, newlines, '#', 'X', 'O' and 'P'");
    cr_assert_eq(parse("#PXO\0#", 6, &report), MAP_BAD_CHARACTER);
    cr_assert_eq(report.column, 5);
    cr_assert_eq(report.byte, 0);
    cr_assert_eq(parse("o", 1, &report), MAP_BAD_CHARACTER);
    cr_assert_eq(parse("x", 1, &report), MAP_BAD_CHARACTER);
    cr_assert_eq(parse("p", 1, &report), MAP_BAD_CHARACTER);
    cr_assert_eq(parse("\x7f", 1, &report), MAP_BAD_CHARACTER);
    expect_message(&report, "line 1, column 1: the byte 0x7f is not allowed: "
        "a map holds only spaces, newlines, '#', 'X', 'O' and 'P'");
}

Test(map, needs_exactly_one_player)
{
    map_report_t report;

    cr_assert_eq(parse("#####\n# XO#\n#####\n", 18, &report),
        MAP_NO_PLAYER);
    expect_message(&report, "no player 'P' on the map");
    cr_assert_eq(parse("######\n#PXO #\n# P  #\n# P  #\n", 28, &report),
        MAP_SEVERAL_PLAYERS);
    cr_assert_eq(report.line, 3);
    cr_assert_eq(report.column, 3);
    expect_message(&report, "line 3, column 3: a second player 'P', the map "
        "needs exactly one");
}

Test(map, needs_a_box_and_enough_storage)
{
    map_report_t report;

    cr_assert_eq(parse_text("#####\n#P O#\n#####\n", &report), MAP_NO_BOX);
    expect_message(&report, "no box 'X' on the map");
    cr_assert_eq(parse_text("########\n#P XX O#\n########\n", &report),
        MAP_TOO_FEW_STORAGE);
    expect_message(&report, "2 boxes 'X' but only 1 storage location 'O'");
    cr_assert_eq(parse_text("####\n#PX#\n####\n", &report),
        MAP_TOO_FEW_STORAGE);
    expect_message(&report, "1 box 'X' but only 0 storage locations 'O'");
}

Test(map, checks_characters_before_counts)
{
    map_report_t report;

    cr_assert_eq(parse("PP?", 3, &report), MAP_BAD_CHARACTER);
}

Test(map, refuses_a_map_too_large_for_memory)
{
    size_t width = 1025;
    size_t length = width + 1 + 1024;
    char *text = malloc(length);
    map_report_t report;

    cr_assert_not_null(text);
    for (size_t i = 0; i < width; i++)
        text[i] = ' ';
    text[0] = 'P';
    text[1] = 'X';
    text[2] = 'O';
    for (size_t i = width; i < length; i++)
        text[i] = '\n';
    cr_assert_eq(parse(text, length, &report), MAP_TOO_LARGE);
    expect_message(&report, "the map is too large: 1025 columns by 1025 "
        "lines");
    cr_assert_eq(parse(text, length - 1, &report), MAP_TOO_LARGE);
    cr_assert_neq(parse(text, length - 2, &report), MAP_TOO_LARGE);
    cr_assert_eq(report.width * report.height, 1025 * 1023);
    free(text);
}

Test(map, describes_the_remaining_cases)
{
    map_report_t report = { .status = MAP_OK };

    expect_message(&report, "the map is valid");
    report.status = MAP_NO_MEMORY;
    report.width = 1;
    report.height = 2;
    expect_message(&report, "not enough memory for a map of 1 column by 2 "
        "lines");
}
