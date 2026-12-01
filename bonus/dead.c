/*
** EPITECH PROJECT, 2023
** my_sokoban
** File description:
** Bonus: dead squares, from which no push can bring a box to storage
*/

#include "deadlock_parts.h"

/*
** Pulls every box back from every storage location: a square is live when a
** box on it could be pushed to one, the other boxes aside, and distance says
** in how few pushes. A box on any other square is lost, whatever happens next.
*/
void find_live(analysis_t *analysis)
{
    const map_t *map = analysis->map;
    size_t tail = 0;
    size_t box;
    size_t player;

    for (size_t s = 0; s < analysis->squares; s++) {
        analysis->live[s] = map->tiles[s] == TILE_STORAGE;
        analysis->distance[s] = 0;
        if (analysis->live[s])
            analysis->queue[tail++] = (unsigned int)s;
    }
    for (size_t head = 0; head < tail; head++)
        for (int d = 0; d < 4; d++)
            if (neighbour(analysis, analysis->queue[head], d ^ 1, &box)
                && !analysis->live[box]
                && neighbour(analysis, box, d ^ 1, &player)) {
                analysis->live[box] = true;
                analysis->distance[box] =
                    analysis->distance[analysis->queue[head]] + 1;
                analysis->queue[tail++] = (unsigned int)box;
            }
}

/*
** The squares a box on SQUARE can be pushed to, the other boxes aside, in
** queue[0] onwards and marked reached: their number.
*/
size_t push_closure(analysis_t *analysis, size_t square)
{
    unsigned int mark = next_generation(analysis);
    size_t tail = 1;
    size_t to;
    size_t player;

    analysis->stamp[square] = mark;
    analysis->queue[0] = (unsigned int)square;
    for (size_t head = 0; head < tail; head++)
        for (int d = 0; d < 4; d++)
            if (neighbour(analysis, analysis->queue[head], d, &to)
                && analysis->stamp[to] != mark
                && neighbour(analysis, analysis->queue[head], d ^ 1, &player)) {
                analysis->stamp[to] = mark;
                analysis->queue[tail++] = (unsigned int)to;
            }
    return tail;
}

static bool blocked(const analysis_t *analysis, size_t square, int direction)
{
    size_t next;

    return !neighbour(analysis, square, direction, &next);
}

/* Every square of the closure has a wall on the same side: the box slides along it. */
static bool along_a_wall(const analysis_t *analysis, size_t count)
{
    for (int d = 0; d < 4; d++) {
        size_t i = 0;
        while (i < count && blocked(analysis, analysis->queue[i], d))
            i++;
        if (i == count)
            return true;
    }
    return false;
}

static loss_t kind_of(const analysis_t *analysis, size_t square,
    size_t count)
{
    if (count == 1 && (blocked(analysis, square, 0)
        || blocked(analysis, square, 1)) && (blocked(analysis, square, 2)
        || blocked(analysis, square, 3)))
        return LOSS_CORNER;
    if (count > 1 && along_a_wall(analysis, count))
        return LOSS_WALL;
    return LOSS_DEAD_SQUARE;
}

/* The first box on a dead square, with the squares it can still be pushed to. */
bool dead_box(analysis_t *analysis, const game_t *game)
{
    size_t count;

    for (size_t s = 0; s < analysis->squares; s++) {
        if (!game->boxes[s] || analysis->live[s])
            continue;
        count = push_closure(analysis, s);
        for (size_t i = 1; i < count; i++)
            analysis->marks[analysis->queue[i]] |= MARK_SQUARE;
        analysis->marks[s] |= MARK_BOX;
        analysis->loss = kind_of(analysis, s, count);
        analysis->involved = 1;
        return true;
    }
    return false;
}
