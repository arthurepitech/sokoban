/*
** EPITECH PROJECT, 2023
** my_sokoban
** File description:
** Bonus: freeze deadlocks. A box is frozen when it can move along
** neither axis: a wall on one side, dead squares on both, or a box on one
** side that is frozen itself, the first box counting as a wall meanwhile (it
** cannot leave while the other stays). Two by two blocks are one case of it.
** A frozen box off storage can never be stored: the level is lost.
*/

#include "deadlock_parts.h"

static bool frozen(analysis_t *analysis, size_t square);

/* The other end of AXIS (0: up and down, 1: left and right) from SQUARE. */
static bool side(const analysis_t *analysis, size_t square, int direction,
    size_t *next)
{
    return neighbour(analysis, square, direction, next)
        && !analysis->frozen_mark[*next];
}

static bool axis_blocked(analysis_t *analysis, size_t square, int axis)
{
    size_t one;
    size_t other;

    if (!side(analysis, square, axis * 2, &one)
        || !side(analysis, square, axis * 2 + 1, &other))
        return true;
    if (!analysis->live[one] && !analysis->live[other])
        return true;
    return (analysis->occupied[one] && frozen(analysis, one))
        || (analysis->occupied[other] && frozen(analysis, other));
}

/* A box proven frozen in two branches is listed once: the list never outgrows the boxes. */
static bool listed_already(const analysis_t *analysis, size_t square)
{
    for (size_t i = 0; i < analysis->involved; i++)
        if (analysis->child[i] == square)
            return true;
    return false;
}

/*
** The boxes found frozen are listed in child[]; a branch that fails takes
** its own back. freeze_steps bounds the work: when it runs out the box
** counts as free, which can only miss a deadlock, never invent one.
*/
static bool frozen(analysis_t *analysis, size_t square)
{
    size_t listed = analysis->involved;
    bool result;

    if (analysis->freeze_steps == 0)
        return false;
    analysis->freeze_steps--;
    analysis->frozen_mark[square] = true;
    result = axis_blocked(analysis, square, 0)
        && axis_blocked(analysis, square, 1);
    analysis->frozen_mark[square] = false;
    if (!result)
        analysis->involved = listed;
    else if (!listed_already(analysis, square))
        analysis->child[analysis->involved++] = (unsigned int)square;
    return result;
}

static void start(analysis_t *analysis)
{
    analysis->involved = 0;
    analysis->freeze_steps = 16 * (analysis->boxes + 4);
}

/* The box on SQUARE, among the boxes of occupied, is frozen with a box off storage. */
bool frozen_off_storage(analysis_t *analysis, size_t square)
{
    start(analysis);
    if (!frozen(analysis, square))
        return false;
    for (size_t i = 0; i < analysis->involved; i++)
        if (analysis->map->tiles[analysis->child[i]] != TILE_STORAGE)
            return true;
    return false;
}

/* The box on SQUARE can never move again, wherever it is. */
bool frozen_in_place(analysis_t *analysis, size_t square)
{
    start(analysis);
    return frozen(analysis, square);
}

/* The first frozen group with a box off storage, its boxes marked. */
bool frozen_box(analysis_t *analysis, const game_t *game)
{
    for (size_t s = 0; s < analysis->squares; s++)
        analysis->occupied[s] = game->boxes[s];
    for (size_t s = 0; s < analysis->squares; s++) {
        if (!game->boxes[s] || !frozen_off_storage(analysis, s))
            continue;
        for (size_t i = 0; i < analysis->involved; i++)
            analysis->marks[analysis->child[i]] |= MARK_BOX;
        analysis->loss = LOSS_FROZEN;
        return true;
    }
    return false;
}
