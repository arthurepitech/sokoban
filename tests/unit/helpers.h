/*
** EPITECH PROJECT, 2023
** my_sokoban
** File description:
** Helpers shared by the unit tests
*/

#ifndef HELPERS_H_
    #define HELPERS_H_

    #include <criterion/criterion.h>
    #include "game.h"
    #include "map.h"
    #include "text.h"

/* A map and a game on it, built from TEXT, which must be a valid map. */
typedef struct board_s {
    map_t map;
    game_t game;
} board_t;

static inline void board_open(board_t *board, const char *text)
{
    map_report_t report;

    cr_assert_eq(map_parse(&board->map, text, text_length(text), &report),
        MAP_OK, "not a valid map:\n%s", text);
    cr_assert(game_init(&board->game, &board->map));
}

static inline void board_close(board_t *board)
{
    game_free(&board->game);
    map_free(&board->map);
}

static inline size_t at(const board_t *board, size_t x, size_t y)
{
    return y * board->map.width + x;
}

/* Plays MOVES, written u d l r, and returns how many pushed a box. */
static inline size_t play(board_t *board, const char *moves)
{
    size_t pushes = 0;
    direction_t direction;

    for (size_t i = 0; moves[i] != '\0'; i++) {
        direction = moves[i] == 'u' ? DIRECTION_UP : moves[i] == 'd'
            ? DIRECTION_DOWN : moves[i] == 'l' ? DIRECTION_LEFT
            : DIRECTION_RIGHT;
        pushes += game_move(&board->game, direction) == MOVE_PUSHED;
    }
    return pushes;
}

/* The board as the player sees it: one line per map line, '\n' after each. */
static inline void board_text(const board_t *board, char *out, size_t size)
{
    text_buffer_t buffer;
    bool on_storage;

    buffer_init(&buffer, out, size);
    for (size_t y = 0; y < board->map.height; y++) {
        for (size_t x = 0; x < board->map.width; x++)
            buffer_add_char(&buffer, game_square(&board->game,
                at(board, x, y), &on_storage));
        buffer_add_char(&buffer, '\n');
    }
}

/* Deterministic pseudo-random numbers (a 64-bit linear congruential generator). */
static inline unsigned int next_random(unsigned long long *seed, unsigned int range)
{
    *seed = *seed * 6364136223846793005ULL + 1442695040888963407ULL;
    return (unsigned int)(*seed >> 33) % range;
}

/*
** A random closed map: walls around a grid of walls, floor, boxes, storage and
** one player, one line each. Some are refused (a box in a closed room, too
** few storage locations): the callers draw another.
*/
static inline void random_map(unsigned long long *seed, char *text)
{
    size_t width = 3 + next_random(seed, 6);
    size_t height = 3 + next_random(seed, 5);
    size_t squares = width * height;
    size_t boxes = 1 + next_random(seed, 3);
    size_t i = 0;
    char grid[64];

    for (size_t s = 0; s < squares; s++)
        grid[s] = next_random(seed, 4) == 0 ? '#' : ' ';
    grid[next_random(seed, (unsigned int)squares)] = 'P';
    for (size_t placed = 0; placed < 2 * boxes; ) {
        size_t s = next_random(seed, (unsigned int)squares);
        if (grid[s] == 'P' || grid[s] == 'X' || grid[s] == 'O')
            continue;
        grid[s] = placed % 2 == 0 ? 'X' : 'O';
        placed++;
    }
    for (size_t y = 0; y < height + 2; y++) {
        for (size_t x = 0; x < width + 2; x++)
            text[i++] = y == 0 || x == 0 || y == height + 1 || x == width + 1
                ? '#' : grid[(y - 1) * width + x - 1];
        text[i++] = '\n';
    }
    text[i] = '\0';
}

#endif /* !HELPERS_H_ */
