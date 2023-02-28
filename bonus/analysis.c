/*
** EPITECH PROJECT, 2023
** my_sokoban
** File description:
** Bonus: the check run after each move. The subject's rule first, then
** the positions already proven solvable, then the detectors, which explain a
** loss, then the exact search, which proves what they cannot. When the
** search runs out of budget and no detector fired, nothing is declared.
*/

#include <stdlib.h>
#include "deadlock_parts.h"

/*
** Above this many boxes times storage locations, the matching is not tried:
** its table would hold that many cells, and each check would fill it.
*/
static const size_t MATCHING_LIMIT = (size_t)1 << 16;

/*
** The words the search may fill: the start, then four pushes per box for
** each position it expands, within its budget; no more than SEARCH_WORDS.
*/
static size_t search_words(size_t budget, size_t boxes)
{
    size_t positions;

    if (budget > SEARCH_WORDS)
        return SEARCH_WORDS;
    positions = 2 + budget * 4 * boxes;
    if (positions > SEARCH_WORDS / (boxes + 1))
        return SEARCH_WORDS;
    return positions * (boxes + 1);
}

/* COUNT cells of SIZE bytes; clears OK when there is no memory for them. */
static void *table(size_t count, size_t size, bool *ok)
{
    void *cells = malloc((count == 0 ? 1 : count) * size);

    *ok = *ok && cells != NULL;
    return cells;
}

/* One cell per square of the map. */
static bool allocate_squares(analysis_t *a, size_t squares)
{
    bool ok = true;

    a->live = table(squares, sizeof(bool), &ok);
    a->distance = table(squares, sizeof(unsigned int), &ok);
    a->step = table(4 * squares, sizeof(unsigned int), &ok);
    a->reach = table(squares, sizeof(unsigned long long), &ok);
    a->order = table(squares, sizeof(unsigned int), &ok);
    a->low = table(squares, sizeof(unsigned int), &ok);
    a->cut = table(squares, sizeof(unsigned int), &ok);
    a->walk = table(squares + 1, sizeof(unsigned int), &ok);
    a->walk_side = table(squares + 1, 1, &ok);
    a->marks = table(squares, 1, &ok);
    a->occupied = table(squares, sizeof(bool), &ok);
    a->frozen_mark = table(squares, sizeof(bool), &ok);
    a->in_corral = table(squares, sizeof(bool), &ok);
    a->stamp = table(squares, sizeof(unsigned int), &ok);
    a->queue = table(squares, sizeof(unsigned int), &ok);
    a->corral = table(squares, sizeof(unsigned int), &ok);
    a->storage_of = table(squares, sizeof(unsigned int), &ok);
    return ok;
}

/* One cell per box or storage location, and the positions of the searches. */
static bool allocate_positions(analysis_t *a, size_t n, size_t k)
{
    size_t words = search_words(a->budget, n);
    bool ok = true;

    a->key = table(n + 1, sizeof(unsigned int), &ok);
    a->child = table(n + 1, sizeof(unsigned int), &ok);
    a->list = table(n + 1, sizeof(unsigned int), &ok);
    a->last = table(n + 1, sizeof(unsigned int), &ok);
    a->moves = table(4 * n, sizeof(unsigned int), &ok);
    a->heap = table(words / 2, sizeof(unsigned long long), &ok);
    a->owner = table(k, sizeof(unsigned int), &ok);
    a->storage_box = table(k, sizeof(unsigned int), &ok);
    a->storage_seen = NULL;
    if (n * k <= MATCHING_LIMIT)
        a->storage_seen = table(2 * n * k, sizeof(bool), &ok);
    ok = positions_init(&a->found, words) && ok;
    return positions_init(&a->solvable, SOLVABLE_WORDS) && ok;
}

static void clear(analysis_t *a)
{
    size_t storage = 0;

    for (size_t s = 0; s < a->squares; s++) {
        a->marks[s] = 0;
        a->occupied[s] = false;
        a->frozen_mark[s] = false;
        a->in_corral[s] = false;
        a->stamp[s] = 0;
        a->order[s] = 0;
        a->cut[s] = 0;
        a->storage_of[s] = a->map->tiles[s] == TILE_STORAGE
            ? (unsigned int)storage++ : NO_POSITION;
    }
    a->generation = 0;
    a->order_last = 0;
    a->last_known = false;
    positions_reset(&a->found, a->boxes);
    positions_reset(&a->solvable, a->boxes);
}

/* BUDGET: the positions one check may expand, so its time has a bound. */
bool analysis_init(analysis_t *a, const map_t *map, size_t budget)
{
    bool squares;
    bool positions;

    a->map = map;
    a->settled = settled_for(map);
    a->squares = map->width * map->height;
    a->budget = budget;
    a->boxes = map->box_count;
    a->loss = LOSS_NONE;
    a->nodes = 0;
    squares = allocate_squares(a, a->squares);
    positions = allocate_positions(a, map->box_count, map->storage_count);
    if (!squares || !positions) {
        analysis_free(a);
        return false;
    }
    clear(a);
    find_steps(a);
    find_live(a);
    find_reach(a);
    return true;
}

/* Once per analysis_init that succeeded: a failed one has freed everything. */
void analysis_free(analysis_t *a)
{
    void *parts[] = { a->live, a->distance, a->step, a->reach, a->order,
        a->low, a->cut, a->walk, a->walk_side, a->marks,
        a->occupied, a->frozen_mark, a->in_corral, a->stamp, a->queue,
        a->corral, a->storage_of, a->key, a->child, a->list, a->last,
        a->moves, a->heap, a->owner, a->storage_box, a->storage_seen };

    for (size_t i = 0; i < sizeof(parts) / sizeof(parts[0]); i++)
        free(parts[i]);
    positions_free(&a->found);
    positions_free(&a->solvable);
}
