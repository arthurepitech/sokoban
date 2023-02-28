/*
** EPITECH PROJECT, 2023
** my_sokoban
** File description:
** Bonus: where the player can walk without pushing anything
*/

#include "deadlock_parts.h"

bool is_open(const map_t *map, size_t square)
{
    return map->tiles[square] == TILE_FLOOR
        || map->tiles[square] == TILE_STORAGE;
}

/* The open square (floor or storage) next to each square, in each direction, once per map. */
void find_steps(analysis_t *analysis)
{
    const map_t *map = analysis->map;
    size_t next;

    for (size_t s = 0; s < analysis->squares; s++)
        for (int d = 0; d < 4; d++)
            analysis->step[s * 4 + (size_t)d] =
                game_step(map, s, (direction_t)d, &next) && is_open(map, next)
                ? (unsigned int)next : NO_POSITION;
}

void load_boxes(analysis_t *analysis, const unsigned int *key, size_t count,
    bool on)
{
    for (size_t i = 0; i < count; i++)
        analysis->occupied[key[i]] = on;
}

bool reached(const analysis_t *analysis, size_t square)
{
    return analysis->stamp[square] == analysis->generation;
}

unsigned int next_generation(analysis_t *analysis)
{
    analysis->generation++;
    if (analysis->generation == 0) {
        for (size_t s = 0; s < analysis->squares; s++)
            analysis->stamp[s] = 0;
        analysis->generation = 1;
    }
    return analysis->generation;
}

/*
** Marks the squares the player reaches from PLAYER, around the boxes of
** occupied, and returns the first of them: the region in one number.
*/
/*
** Marks the squares the player reaches from PLAYER without pushing, as the
** current generation; returns the first of them, which names the area. The
** search spends most of its time here: the loop stays on plain arrays.
*/
unsigned int player_region(analysis_t *analysis, size_t player)
{
    unsigned int mark = next_generation(analysis);
    const unsigned int *step = analysis->step;
    const bool *occupied = analysis->occupied;
    unsigned int *stamp = analysis->stamp;
    unsigned int *queue = analysis->queue;
    unsigned int first = (unsigned int)player;
    size_t tail = 1;

    stamp[player] = mark;
    queue[0] = (unsigned int)player;
    for (size_t head = 0; head < tail; head++) {
        const unsigned int *next = step + (size_t)queue[head] * 4;
        first = queue[head] < first ? queue[head] : first;
        for (int d = 0; d < 4; d++)
            if (next[d] != NO_POSITION && !occupied[next[d]]
                && stamp[next[d]] != mark) {
                stamp[next[d]] = mark;
                queue[tail++] = next[d];
            }
    }
    return first;
}
