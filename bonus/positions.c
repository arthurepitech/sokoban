/*
** EPITECH PROJECT, 2023
** my_sokoban
** File description:
** Bonus: a set of positions, for the search (its transposition table)
** and for the positions already proven solvable
*/

#include <stdlib.h>
#include "deadlock_parts.h"

/*
** WORDS is the size of the pool: a position of COUNT boxes takes COUNT + 1
** of them, so it never holds more than WORDS / 2 positions.
*/
bool positions_init(position_set_t *set, size_t words)
{
    set->words = words;
    set->count = 0;
    set->capacity = 0;
    set->used = 0;
    set->table_size = 1;
    while (set->table_size < words)
        set->table_size *= 2;
    set->pool = malloc(words * sizeof(unsigned int));
    set->parent = malloc(words / 2 * sizeof(unsigned int));
    set->slot = malloc(words / 2 * sizeof(unsigned int));
    set->table = malloc(set->table_size * sizeof(unsigned int));
    if (set->table != NULL)
        for (size_t i = 0; i < set->table_size; i++)
            set->table[i] = NO_POSITION;
    return set->pool != NULL && set->parent != NULL && set->slot != NULL
        && set->table != NULL;
}

void positions_free(position_set_t *set)
{
    free(set->pool);
    free(set->parent);
    free(set->slot);
    free(set->table);
    set->pool = NULL;
    set->parent = NULL;
    set->slot = NULL;
    set->table = NULL;
}

/* Empties the set, for positions of COUNT boxes: only the slots in use are cleared. */
void positions_reset(position_set_t *set, size_t count)
{
    for (size_t i = 0; i < set->used; i++)
        set->table[set->slot[i]] = NO_POSITION;
    set->count = count;
    set->capacity = set->words / (count + 1);
    set->used = 0;
}

static size_t hash(const unsigned int *key, size_t words)
{
    size_t h = 2166136261u;

    for (size_t i = 0; i < words; i++) {
        h ^= key[i];
        h *= 16777619u;
        h ^= h >> 15;
    }
    return h;
}

/* The order of two keys of WORDS words: negative, zero or positive. */
int key_compare(const unsigned int *left, const unsigned int *right,
    size_t words)
{
    for (size_t i = 0; i < words; i++)
        if (left[i] != right[i])
            return left[i] < right[i] ? -1 : 1;
    return 0;
}

/*
** The id of KEY (its boxes, then its player), added when ADD and new;
** NO_POSITION when it is absent, or when the set is full.
*/
unsigned int positions_find(position_set_t *set, const unsigned int *key,
    bool add)
{
    size_t words = set->count + 1;
    size_t slot = hash(key, words) & (set->table_size - 1);
    unsigned int id;

    while ((id = set->table[slot]) != NO_POSITION) {
        if (key_compare(set->pool + (size_t)id * words, key, words) == 0)
            return id;
        slot = (slot + 1) & (set->table_size - 1);
    }
    if (!add || set->used == set->capacity)
        return NO_POSITION;
    id = (unsigned int)set->used++;
    for (size_t i = 0; i < words; i++)
        set->pool[(size_t)id * words + i] = key[i];
    set->parent[id] = NO_POSITION;
    set->slot[id] = (unsigned int)slot;
    set->table[slot] = id;
    return id;
}

const unsigned int *positions_at(const position_set_t *set, unsigned int id)
{
    return set->pool + (size_t)id * (set->count + 1);
}
