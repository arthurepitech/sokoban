/*
** EPITECH PROJECT, 2023
** my_sokoban
** File description:
** Bonus: corral deadlocks. A corral is an area the player cannot enter,
** fenced by boxes. Its boxes alone, every other box taken off the board, must
** still reach storage: taking boxes away only makes a level easier, so when
** a search proves they cannot, the whole level is lost. A closed diagonal is
** a corral fenced by boxes that touch only at their corners.
*/

#include "deadlock_parts.h"

/* The corral of FIRST: open squares out of the player's area, around no box. */
static size_t fill_corral(analysis_t *analysis, size_t first)
{
    size_t tail = 1;
    size_t next;

    analysis->in_corral[first] = true;
    analysis->corral[0] = (unsigned int)first;
    for (size_t head = 0; head < tail; head++)
        for (int d = 0; d < 4; d++)
            if (neighbour(analysis, analysis->corral[head], d, &next)
                && !analysis->occupied[next]
                && !reached(analysis, next) && !analysis->in_corral[next]) {
                analysis->in_corral[next] = true;
                analysis->corral[tail++] = (unsigned int)next;
            }
    return tail;
}

/* The boxes next to the corral, in order, into list[]; whether one needs to move. */
static size_t fence(analysis_t *analysis, const game_t *game, size_t size,
    bool *work)
{
    size_t count = 0;
    size_t next;

    for (size_t i = 0; i < size; i++)
        for (int d = 0; d < 4; d++)
            if (neighbour(analysis, analysis->corral[i], d, &next)
                && game->boxes[next])
                analysis->frozen_mark[next] = true;
    *work = false;
    for (size_t s = 0; s < analysis->squares; s++) {
        *work |= analysis->in_corral[s]
            && analysis->map->tiles[s] == TILE_STORAGE;
        if (!analysis->frozen_mark[s])
            continue;
        analysis->frozen_mark[s] = false;
        analysis->list[count++] = (unsigned int)s;
        *work |= analysis->map->tiles[s] != TILE_STORAGE;
    }
    return count;
}

static bool corner_to_corner(const analysis_t *analysis, size_t count)
{
    size_t width = analysis->map->width;
    bool diagonal = false;

    for (size_t i = 0; i < count; i++)
        for (size_t j = i + 1; j < count; j++) {
            size_t a = analysis->list[i];
            size_t b = analysis->list[j];
            size_t dx = a % width > b % width ? a % width - b % width
                : b % width - a % width;
            size_t dy = a / width > b / width ? a / width - b / width
                : b / width - a / width;
            if (dx + dy == 1)
                return false;
            diagonal |= dx == 1 && dy == 1;
        }
    return diagonal;
}

/* The fence alone, from the player's square: can it be stored within BUDGET? */
static bool fence_lost(analysis_t *analysis, const game_t *game, size_t count,
    size_t budget)
{
    unsigned int *start = analysis->key;

    for (size_t s = 0; s < analysis->squares; s++)
        analysis->occupied[s] = false;
    for (size_t i = 0; i < count; i++)
        start[i] = analysis->list[i];
    load_boxes(analysis, start, count, true);
    start[count] = player_region(analysis, game->player);
    load_boxes(analysis, start, count, false);
    return search_run(analysis, start, count, budget) == SEARCH_EXHAUSTED;
}

static void mark_corral(analysis_t *analysis, size_t size, size_t count)
{
    for (size_t i = 0; i < count; i++)
        analysis->marks[analysis->list[i]] |= MARK_BOX;
    for (size_t i = 0; i < size; i++)
        analysis->marks[analysis->corral[i]] |= MARK_SQUARE;
    analysis->involved = count;
    analysis->loss = corner_to_corner(analysis, count) ? LOSS_DIAGONAL
        : LOSS_CORRAL;
}

/* The boxes of GAME in occupied, and the player's area marked as reached. */
static void current_region(analysis_t *analysis, const game_t *game)
{
    for (size_t s = 0; s < analysis->squares; s++)
        analysis->occupied[s] = game->boxes[s];
    player_region(analysis, game->player);
}

/* The corral of the open square S, if it is one that needs its fence moved: is it lost? */
static bool corral_lost(analysis_t *analysis, const game_t *game, size_t s,
    size_t budget)
{
    size_t size = fill_corral(analysis, s);
    bool work;
    size_t count = fence(analysis, game, size, &work);
    bool lost;

    if (count == 0 || !work)
        return false;
    lost = fence_lost(analysis, game, count, budget);
    current_region(analysis, game);
    if (lost)
        mark_corral(analysis, size, count);
    return lost;
}

/* BUDGET: the positions all the corrals of this check may expand together. */
bool corral_deadlock(analysis_t *analysis, const game_t *game, size_t budget)
{
    size_t spent = analysis->nodes;

    current_region(analysis, game);
    for (size_t s = 0; s < analysis->squares; s++)
        analysis->in_corral[s] = false;
    for (size_t s = 0; s < analysis->squares; s++) {
        if (!is_open(analysis->map, s) || analysis->occupied[s]
            || reached(analysis, s) || analysis->in_corral[s])
            continue;
        if (analysis->nodes - spent >= budget)
            return false;
        if (corral_lost(analysis, game, s, budget - (analysis->nodes - spent)))
            return true;
    }
    return false;
}
