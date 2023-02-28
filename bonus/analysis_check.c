/*
** EPITECH PROJECT, 2023
** my_sokoban
** File description:
** Bonus: one check of the position of a game, after a move
*/

#include "deadlock_parts.h"

/* The corrals of one check may expand this share of its budget. */
static const size_t CORRAL_SHARE = 8;

/* The position of GAME into key[]: its boxes in order, then the player's region. */
static void current_key(analysis_t *a, const game_t *game)
{
    size_t count = 0;

    for (size_t s = 0; s < a->squares; s++) {
        a->occupied[s] = game->boxes[s];
        if (game->boxes[s])
            a->key[count++] = (unsigned int)s;
    }
    a->key[count] = player_region(a, game->player);
    for (size_t s = 0; s < a->squares; s++)
        a->occupied[s] = false;
}

/* Every position from the start of the search to GOAL can be solved: they are kept. */
void remember_solution(analysis_t *a, unsigned int goal)
{
    if (a->found.count != a->boxes)
        return;
    for (unsigned int id = goal; id != NO_POSITION; id = a->found.parent[id]) {
        if (positions_find(&a->solvable, positions_at(&a->found, id), true)
            != NO_POSITION)
            continue;
        positions_reset(&a->solvable, a->boxes);
        positions_find(&a->solvable, positions_at(&a->found, id), true);
    }
}

static verdict_t lost(analysis_t *a, const game_t *game, loss_t loss)
{
    a->last_known = false;
    if (loss != LOSS_NONE) {
        a->loss = loss;
        a->involved = 0;
        for (size_t s = 0; s < a->squares; s++)
            if (game->boxes[s] && a->map->tiles[s] != TILE_STORAGE) {
                a->marks[s] |= MARK_BOX;
                a->involved++;
            }
    }
    return VERDICT_LOST;
}

static void start_check(analysis_t *a)
{
    for (size_t s = 0; s < a->squares; s++)
        a->marks[s] = 0;
    a->loss = LOSS_NONE;
    a->nodes = 0;
    a->involved = 0;
    a->reachable = 0;
}

/* Walking inside the player's region changes nothing: the last verdict stands. */
static bool same_as_last(const analysis_t *a)
{
    if (!a->last_known)
        return false;
    for (size_t i = 0; i <= a->boxes; i++)
        if (a->last[i] != a->key[i])
            return false;
    return true;
}

static verdict_t remember(analysis_t *a, verdict_t verdict)
{
    for (size_t i = 0; i <= a->boxes; i++)
        a->last[i] = a->key[i];
    a->last_known = true;
    a->last_verdict = verdict;
    return verdict;
}

/*
** What the detectors leave to search: a position settled ahead of time,
** then the corrals, with an eighth of the budget (their boxes alone make a
** far smaller search, which proves most of these losses and points at
** them), then the whole search with what is left: one check never expands
** more than the budget, corrals and search together.
*/
static verdict_t settle(analysis_t *a, game_t *game)
{
    int settled = settled_verdict(a->settled, a->key);
    search_result_t result;

    if (settled >= 0)
        return settled ? lost(a, game, LOSS_SEARCH) : VERDICT_SOLVABLE;
    if (corral_deadlock(a, game, a->budget / CORRAL_SHARE))
        return lost(a, game, LOSS_NONE);
    current_key(a, game);
    result = search_run(a, a->key, a->boxes, a->budget - a->nodes);
    if (result == SEARCH_SOLVED)
        return VERDICT_SOLVABLE;
    if (result == SEARCH_EXHAUSTED)
        return lost(a, game, LOSS_SEARCH);
    return VERDICT_OPEN;
}

verdict_t analysis_check(analysis_t *a, game_t *game)
{
    game_status_t status = game_status(game);
    verdict_t verdict;

    start_check(a);
    if (status == GAME_SOLVED)
        return VERDICT_SOLVABLE;
    if (status == GAME_STUCK)
        return lost(a, game, LOSS_STUCK);
    current_key(a, game);
    if (same_as_last(a))
        return a->last_verdict;
    if (positions_find(&a->solvable, a->key, false) != NO_POSITION)
        return remember(a, VERDICT_SOLVABLE);
    if (dead_box(a, game) || frozen_box(a, game) || unmatched_boxes(a, game))
        return lost(a, game, LOSS_NONE);
    verdict = settle(a, game);
    current_key(a, game);
    return verdict == VERDICT_LOST ? verdict : remember(a, verdict);
}
