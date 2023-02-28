/*
** EPITECH PROJECT, 2023
** my_sokoban
** File description:
** Bonus: the player's area of a position in the search, walked once
** for all its pushes. A depth first walk (Tarjan's low links) finds the
** squares whose loss would cut the area in two. A push moves a box from B
** to T and leaves the player on B: unless T is such a square, or B opens on
** an area that was closed, the new area is the old one without T, with B,
** and its first square follows without walking it again.
*/

#include "deadlock_parts.h"

/* A square belongs to the area of this walk when it was numbered after BASE. */
static bool inside(const analysis_t *a, size_t square)
{
    return a->order[square] > a->order_base;
}

static void keep_first(analysis_t *a, unsigned int square)
{
    if (square < a->first) {
        a->second = a->first;
        a->first = square;
    } else if (square < a->second) {
        a->second = square;
    }
}

static void enter(analysis_t *a, unsigned int square, size_t *top)
{
    a->order[square] = ++a->order_last;
    a->low[square] = a->order_last;
    a->walk[++*top] = square;
    a->walk_side[*top] = 0;
    keep_first(a, square);
}

/*
** Back from the square at TOP to the one under it on the walk: its low link,
** and whether it cuts. The first square of the walk (at 1) cuts only when
** the walk left it more than once, which region_walk counts.
*/
static void leave(analysis_t *a, size_t top)
{
    unsigned int square = a->walk[top];
    unsigned int under = a->walk[top - 1];

    if (a->low[square] < a->low[under])
        a->low[under] = a->low[square];
    if (top > 2 && a->low[square] >= a->order[under])
        a->cut[under] = a->order_base;
}

static void start_walk(analysis_t *a)
{
    if (a->order_last > (unsigned int)-1 - a->squares - 2) {
        for (size_t s = 0; s < a->squares; s++) {
            a->order[s] = 0;
            a->cut[s] = 0;
        }
        a->order_last = 0;
    }
    a->order_base = a->order_last + 1;
    a->order_last = a->order_base;
    a->first = (unsigned int)-1;
    a->second = (unsigned int)-1;
}

void region_walk(analysis_t *a, size_t root)
{
    size_t top = 0;
    size_t children = 0;
    size_t next;

    start_walk(a);
    a->walk[0] = NO_POSITION;
    enter(a, (unsigned int)root, &top);
    while (top > 0) {
        unsigned int square = a->walk[top];
        if (a->walk_side[top] == 4) {
            if (top > 1)
                leave(a, top);
            top--;
            continue;
        }
        if (!neighbour(a, square, a->walk_side[top]++, &next)
            || a->occupied[next] || next == a->walk[top - 1])
            continue;
        if (!inside(a, next)) {
            children += top == 1;
            enter(a, (unsigned int)next, &top);
        } else if (a->order[next] < a->low[square])
            a->low[square] = a->order[next];
    }
    if (children > 1)
        a->cut[root] = a->order_base;
}

bool region_has(const analysis_t *a, size_t square)
{
    return inside(a, square);
}

/* Whether FROM, now free, opens on squares out of the old area: they join it. */
static bool opens_more(const analysis_t *a, size_t from, size_t to)
{
    size_t next;

    for (int d = 0; d < 4; d++)
        if (neighbour(a, from, d, &next) && next != to && !a->occupied[next]
            && !inside(a, next))
            return true;
    return false;
}

/*
** The first square of the area after the box on FROM went to TO, the
** player now on FROM; occupied already shows the box on TO.
*/
unsigned int region_after_push(analysis_t *a, size_t from, size_t to)
{
    bool was_inside = inside(a, to);
    unsigned int first = was_inside && a->first == to ? a->second : a->first;

    if ((was_inside && a->cut[to] == a->order_base)
        || opens_more(a, from, to))
        return player_region(a, from);
    return first < from ? first : (unsigned int)from;
}
