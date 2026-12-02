/*
** EPITECH PROJECT, 2023
** my_sokoban
** File description:
** The centred message shown while the terminal is too small for the map
*/

#include <curses.h>
#include "screen.h"

static const char ENLARGE[] = "Please enlarge the terminal to see the whole map.";

/*
** The end of the longest piece of TEXT from START that fits in WIDTH
** columns, cut at a space when there is one, in the middle of a word if not.
*/
static size_t line_end(const char *text, size_t start, size_t width)
{
    size_t end = start;
    size_t cut = start;

    while (text[end] != '\0' && end - start < width) {
        if (text[end] == ' ')
            cut = end;
        end++;
    }
    if (text[end] == '\0' || text[end] == ' ' || cut == start)
        return end;
    return cut;
}

static size_t next_start(const char *text, size_t end)
{
    while (text[end] == ' ')
        end++;
    return end;
}

static size_t count_lines(const char *text, size_t width)
{
    size_t lines = 0;

    for (size_t start = 0; text[start] != '\0'; lines++)
        start = next_start(text, line_end(text, start, width));
    return lines;
}

static int draw_paragraph(const char *text, int row, size_t width)
{
    size_t end;

    for (size_t start = 0; text[start] != '\0'; row++) {
        end = line_end(text, start, width);
        mvaddnstr(row, (int)((width - (end - start)) / 2), text + start,
            (int)(end - start));
        start = next_start(text, end);
    }
    return row;
}

/* A closed map has walls around its player: its view is at least 3 by 3. */
static void describe_size(const map_t *map, text_buffer_t *needs)
{
    buffer_add(needs, "The map needs ");
    buffer_add_number(needs, map->view.width);
    buffer_add(needs, " columns and ");
    buffer_add_number(needs, map->view.height);
    buffer_add(needs, " lines.");
}

void screen_draw_message(const map_t *map)
{
    char storage[96];
    text_buffer_t needs;
    size_t width = COLS > 0 ? (size_t)COLS : 0;
    size_t lines;
    int row;

    if (width == 0 || LINES <= 0)
        return;
    buffer_init(&needs, storage, sizeof(storage));
    describe_size(map, &needs);
    lines = count_lines(ENLARGE, width) + count_lines(needs.data, width);
    row = (int)lines < LINES ? (LINES - (int)lines) / 2 : 0;
    row = draw_paragraph(ENLARGE, row, width);
    draw_paragraph(needs.data, row, width);
}
