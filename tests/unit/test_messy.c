/*
** EPITECH PROJECT, 2023
** my_sokoban
** File description:
** Unit tests: messy maps (indented, ragged, padded, with stray walls) read as
** the clean map they hold; reading what is drawn gives the same map again
*/

#include "helpers.h"

static void add_spaces(text_buffer_t *out, unsigned int count)
{
    for (unsigned int i = 0; i < count; i++)
        buffer_add_char(out, ' ');
}

/* A closed room of random walls, boxes and storage, with mess all around it. */
static void messy_map(unsigned long long *seed, text_buffer_t *out)
{
    unsigned int width = 3 + next_random(seed, 6);
    unsigned int height = 3 + next_random(seed, 4);
    unsigned int indent = next_random(seed, 4);
    unsigned int boxes = 1 + next_random(seed, 3);
    char grid[64];
    unsigned int s;

    for (s = 0; s < width * height; s++)
        grid[s] = next_random(seed, 5) == 0 ? '#' : ' ';
    grid[next_random(seed, width * height)] = 'P';
    for (unsigned int placed = 0; placed < 2 * boxes; ) {
        s = next_random(seed, width * height);
        if (grid[s] == 'P' || grid[s] == 'X' || grid[s] == 'O')
            continue;
        grid[s] = placed % 2 == 0 ? 'X' : 'O';
        placed++;
    }
    for (unsigned int i = next_random(seed, 3); i > 0; i--)
        buffer_add(out, next_random(seed, 2) ? "\n" : "   \n");
    for (unsigned int y = 0; y < height + 2; y++) {
        add_spaces(out, indent);
        for (unsigned int x = 0; x < width + 2; x++)
            buffer_add_char(out, y == 0 || x == 0 || y == height + 1
                || x == width + 1 ? '#' : grid[(y - 1) * width + x - 1]);
        add_spaces(out, next_random(seed, 4));
        buffer_add_char(out, '\n');
    }
    if (next_random(seed, 2))
        buffer_add(out, "\n  ##   ###\n");
}

/* What is drawn, line by line, without the spaces that end a line. */
static void drawn(const board_t *b, text_buffer_t *out)
{
    const map_view_t *view = &b->map.view;
    bool on_storage;
    size_t end;

    for (size_t y = 0; y < view->height; y++) {
        end = 0;
        for (size_t x = 0; x < view->width; x++)
            if (b->map.tiles[(view->y + y) * b->map.width + view->x + x]
                != TILE_OUTSIDE)
                end = x + 1;
        for (size_t x = 0; x < end; x++)
            buffer_add_char(out, game_square(&b->game, (view->y + y)
                * b->map.width + view->x + x, &on_storage));
        buffer_add_char(out, '\n');
    }
}

static bool parse_board(board_t *b, const char *text)
{
    map_report_t report;

    if (map_parse(&b->map, text, text_length(text), &report) != MAP_OK)
        return false;
    cr_assert(game_init(&b->game, &b->map));
    return true;
}

/* The next messy map of SEED that is valid, in MESSY, read into B. */
static void next_board(unsigned long long *seed, char *messy, size_t size,
    board_t *b)
{
    text_buffer_t out;

    do {
        buffer_init(&out, messy, size);
        messy_map(seed, &out);
    } while (!parse_board(b, messy));
}

Test(messy, the_drawn_map_reads_back_as_the_same_map)
{
    unsigned long long seed = 7;
    char messy[1024];
    char first[1024];
    char second[1024];
    text_buffer_t out;
    board_t a;
    board_t b;

    for (int valid = 0; valid < 3000; valid++) {
        next_board(&seed, messy, sizeof(messy), &a);
        buffer_init(&out, first, sizeof(first));
        drawn(&a, &out);
        cr_assert(parse_board(&b, first), "%s\ndrawn as\n%s", messy, first);
        buffer_init(&out, second, sizeof(second));
        drawn(&b, &out);
        cr_assert_str_eq(second, first, "%s", messy);
        cr_assert_eq(b.map.view.width, b.map.width);
        cr_assert_eq(b.map.box_count, a.map.box_count);
        board_close(&a);
        board_close(&b);
    }
}

Test(messy, normalising_a_normalised_map_changes_nothing)
{
    unsigned long long seed = 11;
    char messy[1024];
    board_t a;
    map_report_t report;
    unsigned char before[256];
    map_view_t view;

    for (int valid = 0; valid < 3000; valid++) {
        next_board(&seed, messy, sizeof(messy), &a);
        cr_assert_leq(a.map.width * a.map.height, sizeof(before));
        for (size_t s = 0; s < a.map.width * a.map.height; s++)
            before[s] = a.map.tiles[s];
        view = a.map.view;
        cr_assert_eq(map_normalise(&a.map, &report), MAP_OK);
        for (size_t s = 0; s < a.map.width * a.map.height; s++)
            cr_assert_eq(a.map.tiles[s], before[s], "%s", messy);
        cr_assert(view.x == a.map.view.x && view.y == a.map.view.y
            && view.width == a.map.view.width
            && view.height == a.map.view.height, "%s", messy);
        board_close(&a);
    }
}
