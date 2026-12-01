/*
** EPITECH PROJECT, 2023
** my_sokoban
** File description:
** Bonus: the matching of the search, kept cheap. The storage locations
** a box could reach from each square, the other boxes aside, are worked out
** once per map as a set of bits; a position whose boxes cannot each have one
** of their own is lost, and the search goes no further down that way.
*/

#include "deadlock_parts.h"

/* Above this many storage locations, the sets do not fit in a word: no cut. */
static const size_t MASK_BITS = 64;

void find_reach(analysis_t *analysis)
{
    size_t count;

    analysis->masks = analysis->map->storage_count <= MASK_BITS;
    for (size_t s = 0; analysis->masks && s < analysis->squares; s++) {
        analysis->reach[s] = 0;
        if (!analysis->live[s])
            continue;
        count = push_closure(analysis, s);
        for (size_t i = 0; i < count; i++)
            if (analysis->storage_of[analysis->queue[i]] != NO_POSITION)
                analysis->reach[s] |= 1ULL
                    << analysis->storage_of[analysis->queue[i]];
    }
}

/* Kuhn's augmenting path from box BOX, over the storage locations not SEEN yet. */
static bool augment(analysis_t *analysis, const unsigned int *key, size_t box,
    unsigned long long *seen)
{
    unsigned long long left = analysis->reach[key[box]] & ~*seen;
    size_t storage;

    while (left != 0) {
        storage = 0;
        while ((left >> storage & 1) == 0)
            storage++;
        left &= left - 1;
        *seen |= 1ULL << storage;
        if (analysis->owner[storage] == NO_POSITION
            || augment(analysis, key, analysis->owner[storage], seen)) {
            analysis->owner[storage] = (unsigned int)box;
            return true;
        }
    }
    return false;
}

/* Whether the COUNT boxes of KEY can each be given a storage location of their own. */
bool storable(analysis_t *analysis, const unsigned int *key, size_t count)
{
    unsigned long long seen;

    if (!analysis->masks)
        return true;
    for (size_t t = 0; t < analysis->map->storage_count; t++)
        analysis->owner[t] = NO_POSITION;
    for (size_t b = 0; b < count; b++) {
        seen = 0;
        if (!augment(analysis, key, b, &seen))
            return false;
    }
    return true;
}
