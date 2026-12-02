/*
** EPITECH PROJECT, 2023
** my_sokoban
** File description:
** Bonus: finding a position among those settled ahead of time for a
** shipped level (bonus/settled.c). A level is known by a fingerprint of its
** squares and boxes, so a map pasted with the same squares gets them too.
*/

#include "deadlock_parts.h"

unsigned long long map_fingerprint(const map_t *map)
{
    unsigned long long hash = 14695981039346656037ULL;
    size_t squares = map->width * map->height;

    hash = (hash ^ map->width) * 1099511628211ULL;
    hash = (hash ^ map->height) * 1099511628211ULL;
    for (size_t s = 0; s < squares; s++)
        hash = (hash ^ ((unsigned long long)map->tiles[s] << 1
            | (map->boxes[s] ? 1 : 0))) * 1099511628211ULL;
    return hash;
}

const settled_t *settled_for(const map_t *map)
{
    unsigned long long fingerprint = map_fingerprint(map);

    for (size_t i = 0; i < SETTLED_LEVELS; i++)
        if (SETTLED[i].fingerprint == fingerprint
            && SETTLED[i].boxes == map->box_count)
            return &SETTLED[i];
    return NULL;
}

/* 1 when KEY is settled lost, 0 when settled solvable, -1 when not settled. */
int settled_verdict(const settled_t *settled, const unsigned int *key)
{
    size_t words;
    size_t low = 0;
    size_t high;
    int order;

    if (settled == NULL)
        return -1;
    words = settled->boxes + 1;
    high = settled->count;
    while (low < high) {
        size_t middle = low + (high - low) / 2;
        order = key_compare(settled->keys + middle * words, key, words);
        if (order == 0)
            return settled->lost[middle];
        if (order < 0)
            low = middle + 1;
        else
            high = middle;
    }
    return -1;
}
