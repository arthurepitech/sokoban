/*
** EPITECH PROJECT, 2023
** my_sokoban
** File description:
** Bonus: bipartite deadlocks. Each box needs a storage location of its
** own among those it can still be pushed to, the other boxes aside (a frozen
** box only its own square). When no one to one matching exists, a group of
** boxes shares fewer storage locations than it has boxes: the level is lost.
*/

#include "deadlock_parts.h"

/* The storage locations box BOX (an index) could reach: one row of storage_seen. */
static bool *reach_of(const analysis_t *analysis, size_t box)
{
    return analysis->storage_seen + box * analysis->map->storage_count
        * 2 + analysis->map->storage_count;
}

static bool *visited(const analysis_t *analysis, size_t box)
{
    return analysis->storage_seen + box * analysis->map->storage_count * 2;
}

/* Kuhn's augmenting path from box BOX; visited storage locations stay marked. */
static bool augment(analysis_t *analysis, size_t box, bool *seen)
{
    size_t storages = analysis->map->storage_count;
    const bool *reach = reach_of(analysis, box);

    for (size_t t = 0; t < storages; t++) {
        if (!reach[t] || seen[t])
            continue;
        seen[t] = true;
        if (analysis->storage_box[t] == NO_POSITION
            || augment(analysis, analysis->storage_box[t], seen)) {
            analysis->storage_box[t] = (unsigned int)box;
            return true;
        }
    }
    return false;
}

static void fill_reach(analysis_t *analysis, const unsigned int *boxes,
    size_t count)
{
    size_t storages = analysis->map->storage_count;
    size_t reached_count;

    for (size_t b = 0; b < count; b++) {
        bool *reach = reach_of(analysis, b);
        for (size_t t = 0; t < storages; t++)
            reach[t] = false;
        if (frozen_in_place(analysis, boxes[b])) {
            if (analysis->storage_of[boxes[b]] != NO_POSITION)
                reach[analysis->storage_of[boxes[b]]] = true;
            continue;
        }
        reached_count = push_closure(analysis, boxes[b]);
        for (size_t i = 0; i < reached_count; i++)
            if (analysis->storage_of[analysis->queue[i]] != NO_POSITION)
                reach[analysis->storage_of[analysis->queue[i]]] = true;
    }
}

/* The group that cannot be matched: the box, and the owners of what it tried. */
static void mark_group(analysis_t *analysis, const unsigned int *boxes,
    size_t box, const bool *seen)
{
    analysis->marks[boxes[box]] |= MARK_BOX;
    analysis->involved = 1;
    analysis->reachable = 0;
    for (size_t t = 0; t < analysis->map->storage_count; t++) {
        if (!seen[t])
            continue;
        analysis->reachable++;
        analysis->involved++;
        analysis->marks[boxes[analysis->storage_box[t]]] |= MARK_BOX;
    }
    for (size_t s = 0; s < analysis->squares; s++)
        if (analysis->storage_of[s] != NO_POSITION
            && seen[analysis->storage_of[s]])
            analysis->marks[s] |= MARK_SQUARE;
}

bool unmatched_boxes(analysis_t *analysis, const game_t *game)
{
    unsigned int *boxes = analysis->list;
    size_t count = 0;
    bool *seen;

    if (analysis->storage_seen == NULL)
        return false;
    for (size_t s = 0; s < analysis->squares; s++) {
        analysis->occupied[s] = game->boxes[s];
        if (game->boxes[s])
            boxes[count++] = (unsigned int)s;
    }
    fill_reach(analysis, boxes, count);
    for (size_t t = 0; t < analysis->map->storage_count; t++)
        analysis->storage_box[t] = NO_POSITION;
    for (size_t b = 0; b < count; b++) {
        seen = visited(analysis, b);
        for (size_t t = 0; t < analysis->map->storage_count; t++)
            seen[t] = false;
        if (!augment(analysis, b, seen)) {
            mark_group(analysis, boxes, b, seen);
            analysis->loss = LOSS_MATCHING;
            return true;
        }
    }
    return false;
}
