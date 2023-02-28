/*
** EPITECH PROJECT, 2023
** my_sokoban
** File description:
** Bonus: the exact search. It walks the positions reachable by pushes
** (the player's region counting as one), never twice, the closest to solved
** first, cutting only positions already lost: a box on a dead square,
** frozen off storage, or boxes that cannot each have a storage location
** of their own. Running out of positions proves the level lost;
** reaching a solved one, or one already proven solvable, proves it is not.
*/

#include "deadlock_parts.h"

/* Pushes left at the least, each box going its own way: 0 when solved. */
static unsigned int distance_of(const analysis_t *analysis,
    const unsigned int *key, size_t count)
{
    unsigned int total = 0;

    for (size_t i = 0; i < count; i++)
        total += analysis->distance[key[i]];
    return total;
}

/* KEY with the box BOX moved to TO, boxes kept in order, into child[]. */
static void moved(analysis_t *analysis, const unsigned int *key, size_t count,
    size_t box, size_t to)
{
    size_t out = 0;
    bool placed = false;

    for (size_t i = 0; i < count; i++) {
        if (key[i] == box)
            continue;
        if (!placed && to < key[i]) {
            analysis->child[out++] = (unsigned int)to;
            placed = true;
        }
        analysis->child[out++] = key[i];
    }
    if (!placed)
        analysis->child[out] = (unsigned int)to;
}

/* The pushes the player can make from its region: box index * 4 + direction. */
static size_t pushes(analysis_t *analysis, const unsigned int *key,
    size_t count)
{
    size_t found = 0;
    size_t from;
    size_t to;

    region_walk(analysis, key[count]);
    for (size_t i = 0; i < count; i++)
        for (int d = 0; d < 4; d++)
            if (neighbour(analysis, key[i], d ^ 1, &from)
                && region_has(analysis, from)
                && neighbour(analysis, key[i], d, &to)
                && !analysis->occupied[to] && analysis->live[to])
                analysis->moves[found++] = (unsigned int)(i * 4 + (size_t)d);
    return found;
}

/* The child of MOVE into child[]; false when it is lost already. */
static bool child_of(analysis_t *analysis, const unsigned int *key,
    size_t count, unsigned int move)
{
    size_t box = key[move / 4];
    size_t to;
    bool lost;

    neighbour(analysis, box, (int)(move % 4), &to);
    analysis->occupied[box] = false;
    analysis->occupied[to] = true;
    lost = frozen_off_storage(analysis, to);
    if (!lost) {
        moved(analysis, key, count, box, to);
        lost = !storable(analysis, analysis->child, count);
    }
    if (!lost)
        analysis->child[count] = region_after_push(analysis, box, to);
    analysis->occupied[to] = false;
    analysis->occupied[box] = true;
    return !lost;
}

/* A solved position, or one a solution was found from already. */
static bool proven(analysis_t *analysis, unsigned int id, size_t count)
{
    const unsigned int *key = positions_at(&analysis->found, id);

    if (distance_of(analysis, key, count) == 0)
        return true;
    return count == analysis->boxes
        && positions_find(&analysis->solvable, key, false) != NO_POSITION;
}

/* Queues the new children of ID; SEARCH_SOLVED as soon as one is proven. */
static search_result_t expand(analysis_t *analysis, unsigned int id,
    size_t count)
{
    position_set_t *set = &analysis->found;
    unsigned int *key = analysis->key;
    size_t moves;
    size_t before;
    unsigned int child;

    for (size_t i = 0; i <= count; i++)
        key[i] = positions_at(set, id)[i];
    load_boxes(analysis, key, count, true);
    moves = pushes(analysis, key, count);
    for (size_t m = 0; m < moves; m++) {
        if (!child_of(analysis, key, count, analysis->moves[m]))
            continue;
        before = set->used;
        child = positions_find(set, analysis->child, true);
        if (child == NO_POSITION) {
            load_boxes(analysis, key, count, false);
            return SEARCH_OUT_OF_BUDGET;
        }
        if (set->used == before)
            continue;
        set->parent[child] = id;
        if (proven(analysis, child, count)) {
            load_boxes(analysis, key, count, false);
            remember_solution(analysis, child);
            return SEARCH_SOLVED;
        }
        heap_push(analysis, distance_of(analysis, analysis->child, count),
            child);
    }
    load_boxes(analysis, key, count, false);
    return SEARCH_EXHAUSTED;
}

/* From START, positions of COUNT boxes, expanding at most BUDGET of them. */
search_result_t search_run(analysis_t *analysis, const unsigned int *start,
    size_t count, size_t budget)
{
    unsigned int first;
    search_result_t result;

    positions_reset(&analysis->found, count);
    analysis->heap_size = 0;
    first = positions_find(&analysis->found, start, true);
    if (proven(analysis, first, count)) {
        remember_solution(analysis, first);
        return SEARCH_SOLVED;
    }
    heap_push(analysis, 0, first);
    for (size_t expanded = 0; analysis->heap_size > 0; expanded++) {
        if (expanded == budget)
            return SEARCH_OUT_OF_BUDGET;
        analysis->nodes++;
        result = expand(analysis, heap_pop(analysis), count);
        if (result != SEARCH_EXHAUSTED)
            return result;
    }
    return SEARCH_EXHAUSTED;
}
